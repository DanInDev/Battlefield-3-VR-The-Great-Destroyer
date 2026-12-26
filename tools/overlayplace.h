// overlaytest.cpp's rows for the HUD's pieces placed one by one (weapon.txt "hudplace", src/hudplacerun.cpp): included there, inside its own namespace, for its
// made-up window (2000 x 1000), its pieces and its reading back.
//   o36 the pause menu, a film, a loading screen, one view, the scope's picture, a scripted scene, the jet, no soldier and no HUD: every pixel as with "hudeye 1"
//   o37 the ammo's and the compass's panels (the compass cut by its mask in the stencil) at their places in both eyes, 2 m away, nothing over the seam, the
//       game's state put back; a scissor rectangle of the game's goes with its draw
//   o37b a marker with its tag read where each eye sees its thing; one with none where the layout has it; a tag behind the player at the view's edge
//   o37c the view kept empty, as a player without a line has it: neither corner panel nor the compass's mask in either eye, in play, hurt, in a scripted scene
//       and after a death; the marker and the text as with "gamehud 1"; the pause menu and the jet to the pixel as before; "hudcorners 1" brings them back
//   o37d the game's words, as a player without a line has them: a name card and a tip cut by its own mask on their panels in both eyes, in play, hurt and in a scripted
//       scene, the corner panels beside them left out; a quick-time event's prompt in a scene only while one waits; the jet to the pixel as before
//   o38 the orange markers taken off 20 px from the ammo's panel, the panel whole
//   o38b an enemy vehicle's orange triangle (nametags.h) over its vehicle in both eyes and left orange; "hudnames 0" (its orange taken off) as o38
//   o39 the time 80 of them take

// A piece drawn the game's way: 12800 bytes of its own, the matrix at floats 4 to 19; then, the test's own, its rectangle in the piece's units and its colour.
constexpr UINT kBlockFloats = 12800 / 4;
constexpr char kBlockShader[] = R"(
cbuffer C : register(b0) { float4 front; float4 row[4]; float4 rect; float4 color; float4 rest[793]; };
void VS(uint id : SV_VertexID, out float4 pos : SV_Position) {
    uint i = id % 6;
    float4 p = float4(i == 1 || i == 4 || i == 5 ? rect.z : rect.x, i == 0 || i == 1 || i == 4 ? rect.w : rect.y, 0, 1);
    pos = float4(dot(row[0], p), dot(row[1], p), 0, dot(row[3], p));
}
float4 PS(float4 pos : SV_Position) : SV_Target { return float4(color.rgb + TAG * 1e-9, color.a); }
)";

struct BlockGpu {
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader *icon = nullptr, *mask = nullptr, *text = nullptr, *backdrop = nullptr;
    ID3D11Buffer* constants = nullptr;
    Sheet arrow, stroke, letters;  // a marker's 128 x 32, the hit indicator's 16 x 16, the letters'
    bool ok = false;
};
BlockGpu g_block;
const hudplace::Tag* g_tagNow = nullptr;  // the game places this tag just before the draw (its time that moment's)

BlockGpu MakeBlockGpu(Gpu& g) {
    BlockGpu b;
    ID3DBlob* code = nullptr;
    // (Each pixel shader its own number: two of the same bytes come back as one object.)
    char number[8];
    D3D_SHADER_MACRO macros[] = {{"TAG", number}, {nullptr, nullptr}};
    const auto tagged = [&](int tag) {
        std::snprintf(number, sizeof(number), "%d", tag);
        return macros;
    };
    if (FAILED(D3DCompile(kBlockShader, sizeof(kBlockShader) - 1, "block", tagged(0), nullptr, "VS", "vs_4_0", 0, 0, &code, nullptr)))
        return b;
    g.device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &b.vs);
    code->Release();
    int next = 0;
    const auto shader = [&](uint64_t sum) {
        ID3D11PixelShader* ps = nullptr;
        ID3DBlob* bytes = nullptr;
        if (FAILED(D3DCompile(kBlockShader, sizeof(kBlockShader) - 1, "block", tagged(++next), nullptr, "PS", "ps_4_0", 0, 0, &bytes, nullptr)))
            return ps;
        if (SUCCEEDED(g.device->CreatePixelShader(bytes->GetBufferPointer(), bytes->GetBufferSize(), nullptr, &ps)))
            test::g_sums[ps] = sum;
        bytes->Release();
        return ps;
    };
    b.icon = shader(hudplace::kIconPs), b.mask = shader(hudplace::kMaskPs), b.text = shader(hudplace::kTextPs), b.backdrop = shader(hudplace::kBackdropPs);
    D3D11_BUFFER_DESC d{};
    d.ByteWidth = kBlockFloats * 4;
    d.Usage = D3D11_USAGE_DYNAMIC;
    d.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    g.device->CreateBuffer(&d, nullptr, &b.constants);
    b.arrow = MakeSheet(g, 128, 32, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone);
    b.stroke = MakeSheet(g, 16, 16, DXGI_FORMAT_BC3_UNORM, hudmarks::kHitIndicator);
    b.letters = MakeSheet(g, 1024, 1024, DXGI_FORMAT_R8_UNORM, hudmarks::kNone);
    b.ok = b.vs && b.icon && b.mask && b.text && b.backdrop && b.constants && b.arrow.view && b.stroke.view && b.letters.view;
    return b;
}

// The game fills a piece's constants and draws: skin.cpp's Unmap tells hudplace as here.
void SetBlockNow(Gpu& g, ID3D11PixelShader* ps, ID3D11ShaderResourceView* sheet, const float* head) {
    ID3D11DeviceContext* ctx = g.ctx;
    if (g_tagNow) {
        hudplace::Tag t = *g_tagNow;
        t.at = GetTickCount();
        hudplace::AddTag(t, 2000, 1000);
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(ctx->Map(g_block.constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, head, 28 * sizeof(float));
        if (hudplace::On())
            hudplace::NoteUpload(g_block.constants, head, kBlockFloats * 4, true);
        ctx->Unmap(g_block.constants, 0);
    }
    ctx->VSSetShader(g_block.vs, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g_block.constants);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &g_block.constants);
    ctx->PSSetShaderResources(0, 1, &sheet);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

// Its constants: a rectangle of the window (px), standing at (ox, oy) of the layout; lean: +1 as the ammo's panel, -1 as the compass's, 0 flat.
std::array<float, 28> BlockOf(float x0, float x1, float y0, float y1, float ox, float oy, int lean, const Color& c, float alpha = 1.0f) {
    const float w = lean ? 1e5f : 1.0f, k = lean ? w : 0.01f, across = 0.5f * kWidth, up = 0.5f * kEye;  // (k: a flat piece's units are small ones)
    std::array<float, 28> b{};
    b[0] = 0.0033f, b[2] = b[3] = 1.0f;
    b[4] = k, b[6] = 0.564f * static_cast<float>(lean), b[7] = ox * w;
    b[9] = k, b[10] = lean ? -1.17f : 0.0f, b[11] = oy * w;
    b[14] = 1.0f;
    b[16] = -0.0511f * static_cast<float>(lean), b[17] = lean ? -0.0531f : 0.0f, b[18] = lean ? 0.933f : 0.0f, b[19] = w;
    b[20] = x0 / across - 1.0f - ox, b[21] = 1.0f - y1 / up - oy, b[22] = x1 / across - 1.0f - ox, b[23] = 1.0f - y0 / up - oy;
    for (int i = 20; i < 24; ++i)
        b[i] *= w / k;
    b[24] = c.r, b[25] = c.g, b[26] = c.b, b[27] = alpha;
    return b;
}

const hudplace::Words kOff = [] {
    hudplace::Words w;
    w.place = 0;
    return w;
}();

struct PlaceRun {
    Picture picture;
    int took = 0;
};
PlaceRun RunPlace(Gpu& g, const HudGpu& h, const Shaders& s, const HudFrame& f, const std::vector<HudPiece>& pieces, const hudplace::Words& words, bool soldier = true,
                  const hudplace::Play& play = {}, int frames = 1) {
    overlay::SetHudEye(1);
    overlay::SetSoldier(true);
    hudplace::SetWords(kOff);
    hudplace::SetPlay(play);
    RunHud(g, h, s, HudFrame{}, {});  // (nothing kept from the row before)
    hudplace::SetWords(words);
    overlay::SetSoldier(soldier);
    PlaceRun r;
    for (int i = 0; i < frames; ++i)
        r.took = RunHud(g, h, s, f, pieces);
    r.picture = g.pixels;
    hudplace::SetWords(kOff);
    hudplace::SetPlay({});
    overlay::SetSoldier(true);
    overlay::SetHudEye(0);
    return r;
}

bool Close(const Box& b, float l, float r, float t, float bottom) {
    return b.count > 0 && std::fabs(b.left - l) <= 1.01f && std::fabs(b.right - r) <= 1.01f && std::fabs(b.top - t) <= 1.01f && std::fabs(b.bottom - bottom) <= 1.01f &&
           b.count == (b.right - b.left) * (b.bottom - b.top);
}

void HudPlaceRows(Gpu& g, const Shaders& s, const HudGpu& h) {
    Defaults();
    overlay::SetHudDepth(0.0f);
    g_block = MakeBlockGpu(g);
    if (!g_block.ok) {
        Skip("o36", "WARP made no shader, buffer or sheet for the pieces with constants of their own (o36-o39)");
        return;
    }
    g_setBlock = &SetBlockNow;
    const float fovWas = test::g_fov;
    test::g_fov = 105.88f * hudplace::kDegree;  // (the owner's: 377.5 px a unit of tangent here)
    hudplace::Words on;
    on.place = 1, on.game = 1;  // (the corner panels shown: "gamehud 1")
    const hudplace::Words off = kOff;

    // The pieces: the ammo's panel, the compass's with its mask before it, a marker, a text, an icon of a menu's.
    const auto ammoAt = BlockOf(1915, 1985, 972, 994, 0.954f, -0.971f, 1, kAmmo), maskAt = BlockOf(30, 90, 960, 990, -0.884f, -0.902f, 0, kBlack, 0.0f),
               compassAt = BlockOf(-200, 300, 966, 984, -0.957f, -0.979f, -1, kMap), markerAt = BlockOf(1305, 1325, 296, 316, 0.315f, 0.388f, 0, kMarker),
               textAt = BlockOf(920, 1040, 390, 400, -0.0688f, 0.208f, 0, kPrompt), iconAt = BlockOf(930, 1100, 410, 500, -0.0713f, 0.172f, 0, kMap);
    Sheet panels = MakeSheet(g, 1024, 512, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone);  // (no eye's square, nor half of one: what the panels' icons are cut from)
    const auto piece = [](const std::array<float, 28>& b, ID3D11PixelShader* ps, ID3D11ShaderResourceView* sheet, HudPiece::Kind kind = HudPiece::kPlain, UINT ref = 0) {
        HudPiece p{0, 0, 0, 0, kBlack};
        p.block = b.data(), p.ps = ps, p.sheet = sheet, p.kind = kind, p.ref = ref;
        return p;
    };
    const HudPiece ammo = piece(ammoAt, g_block.icon, panels.view), mask = piece(maskAt, g_block.mask, g_block.letters.view, HudPiece::kMask, 1),
                   compass = piece(compassAt, g_block.icon, panels.view, HudPiece::kMasked, 1), marker = piece(markerAt, g_block.icon, g_block.arrow.view),
                   text = piece(textAt, g_block.text, g_block.letters.view), icon = piece(iconAt, g_block.icon, panels.view);
    const std::vector<HudPiece> play{ammo, mask, compass, marker, text}, menu{icon, text, {700, 960, 365, 385, kPrompt}};
    {
        HudFrame calm, paused, film, loading, none;
        paused.pictures = Pictures::kPaused, film.pictures = Pictures::kFilm, loading.pictures = Pictures::kLoading, none.pictures = Pictures::kNone;
        hudplace::Play scene, jet;
        scene.scene = true, jet.jet = true;
        const struct {
            const char* what;
            const HudFrame* f;
            const std::vector<HudPiece>* pieces;
            bool soldier, oneView, scope;
            hudplace::Play play;
        } rows[] = {{"pause", &paused, &menu, true, false, false, {}},    {"menu, no soldier", &paused, &menu, false, false, false, {}},
                    {"film", &film, &play, true, false, false, {}},       {"loading", &loading, &play, false, false, false, {}},
                    {"loading, none", &none, &play, false, false, false, {}}, {"one view", &calm, &play, true, true, false, {}},
                    {"scope", &calm, &play, true, false, true, {}},       {"scene", &calm, &play, true, false, false, scene},
                    {"jet", &calm, &play, true, false, false, jet},       {"no soldier, no panel before", &calm, &play, false, false, false, {}}};
        std::string said;
        int wrong = 0;
        for (const auto& r : rows) {
            test::g_rightAtLeft = !r.oneView;
            scopeview::g_drawing = r.scope;
            const PlaceRun a = RunPlace(g, h, s, *r.f, *r.pieces, off, r.soldier, r.play), b = RunPlace(g, h, s, *r.f, *r.pieces, on, r.soldier, r.play);
            int n = 0;
            Differ(a.picture, b.picture, n);
            wrong += n != 0 || a.took != b.took;
            said += (said.empty() ? "" : ", ") + std::string(r.what) + " " + std::to_string(n);
        }
        test::g_rightAtLeft = true;
        scopeview::g_drawing = false;
        const PlaceRun a = RunPlace(g, h, s, calm, play, off), b = RunPlace(g, h, s, calm, play, on);
        int moved = 0;
        Differ(a.picture, b.picture, moved);
        Report("o36", "hudplace 1 changes no pixel of a menu, a film, a loading screen, one view, the scope's picture, a scripted scene or the jet (and does in play)", wrong == 0 && moved > 0,
               "pixels that differ from hudeye 1: %s; in play %d", said.c_str(), moved);
    }
    // Where a piece's rectangle must come out: by the header's own viewports (hudplacetest has those to the pixel).
    hudplace::Eyes eyes;
    eyes.pixels = float(kEye), eyes.fov = test::g_fov, eyes.ipd = 0.064f;
    const auto lands = [&](const hudplace::Placed& at, int shift, const std::array<float, 28>& b, float (&out)[2][4]) {
        eyefx::Viewport v[2];
        hudplace::Viewports(eyes, at, shift, v);
        const float ox = b[7] / b[19], oy = b[11] / b[19], k = b[4] / b[19];
        for (int e = 0; e < 2; ++e) {
            out[e][0] = v[e].x + 0.5f * v[e].w * (1.0f + ox + k * b[20]), out[e][1] = v[e].x + 0.5f * v[e].w * (1.0f + ox + k * b[22]);
            out[e][2] = v[e].y + 0.5f * v[e].h * (1.0f - oy - k * b[23]), out[e][3] = v[e].y + 0.5f * v[e].h * (1.0f - oy - k * b[21]);
        }
    };
    const hudplace::Spot ammoSpot = hudplace::SpotOf(on, hudplace::kAmmo), compassSpot = hudplace::SpotOf(on, hudplace::kCompass);
    const int shift = eyefx::HudShift(eyefx::HudDisparity(eyes.ipd, eyes.pixels, eyes.fov, 2.0f));
    {
        const int lostBefore = g_stateLost;
        const PlaceRun r = RunPlace(g, h, s, HudFrame{}, play, on), hurt = RunPlace(g, h, s, HudFrame{0}, play, on);
        float a[2][4], m[2][4];
        lands(hudplace::OnPanel(ammoSpot, ammoSpot.size), shift, ammoAt, a);
        lands(hudplace::OnPanel(compassSpot, compassSpot.size), shift, maskAt, m);
        float c[2][4];
        lands(hudplace::OnPanel(compassSpot, compassSpot.size), shift, compassAt, c);
        std::string said;
        bool good = true;
        Box first[2];
        for (int e = 0; e < 2; ++e) {
            const int x = e * int(kEye);
            const Box p = Find(r.picture, kAmmo, x, x + int(kEye)), q = Find(r.picture, kMap, x, x + int(kEye));
            good = good && Close(p, a[e][0], a[e][1], a[e][2], a[e][3]) && Close(q, m[e][0], m[e][1], c[e][2], c[e][3]);
            first[e] = p;
            said += (e ? "; right eye ammo " : "left eye ammo ") + Say(p) + ", compass " + Say(q);
        }
        const int apart = first[0].left - (first[1].left - int(kEye));
        int n = 0;
        Differ(r.picture, hurt.picture, n);
        Report("o37", "the ammo's panel and the compass's, cut by its own mask, at their places in both eyes and nowhere else, 2 m away; hurt or not the same; the game's state as it was",
               good && apart == 2 * shift && shift == 6 && n == 0 && r.took == 5 && g_stateLost == lostBefore, "%s; %d px apart (%d a side); hurt %d pixels differ; %d of 5 taken; state lost %d time(s)",
               said.c_str(), apart, shift, n, r.took, g_stateLost - lostBefore);
    }
    {
        // No line at all: the view empty of the corner panels.
        const hudplace::Words none;
        hudplace::Words back;
        back.corners = 1;
        hudplace::Play scene, jet;
        scene.scene = true, jet.jet = true;
        HudFrame paused;
        paused.pictures = Pictures::kPaused;
        const int lostBefore = g_stateLost;
        std::string said;
        bool good = true;
        const struct {
            const char* what;
            HudFrame f;
            bool soldier;
            hudplace::Play play;
        } rows[] = {{"calm", HudFrame{}, true, {}}, {"hurt", HudFrame{0}, true, {}}, {"a scene", HudFrame{}, true, scene}, {"a death", HudFrame{}, false, {}}};
        for (const auto& r : rows) {
            const PlaceRun a = RunPlace(g, h, s, r.f, play, none, r.soldier, r.play);
            const int corners = Find(a.picture, kAmmo, 0, kWidth).count + Find(a.picture, kMap, 0, kWidth).count, others = Find(a.picture, kMarker, 0, kWidth).count;
            good = good && corners == 0 && others > 0 && a.took == 5;
            said += std::string(r.what) + ": " + std::to_string(corners) + " pixels of the panels, " + std::to_string(others) + " of the marker; ";
        }
        // What stays is where "gamehud 1" has it.
        const PlaceRun empty = RunPlace(g, h, s, HudFrame{}, play, none), alone = RunPlace(g, h, s, HudFrame{}, {marker, text}, on), shown = RunPlace(g, h, s, HudFrame{}, play, back),
                       full = RunPlace(g, h, s, HudFrame{}, play, on), menuNow = RunPlace(g, h, s, paused, menu, none), menuWas = RunPlace(g, h, s, paused, menu, off),
                       jetNow = RunPlace(g, h, s, HudFrame{}, play, none, true, jet), jetWas = RunPlace(g, h, s, HudFrame{}, {marker, text}, off, true, jet);
        int rest = 0, corners = 0, menus = 0, jets = 0;
        Differ(empty.picture, alone.picture, rest), Differ(shown.picture, full.picture, corners), Differ(menuNow.picture, menuWas.picture, menus), Differ(jetNow.picture, jetWas.picture, jets);
        Report("o37c", "no line at all: the ammo's and the compass's panels in neither eye, in play, hurt, in a scene, after a death; the rest as with them; the pause menu as before, the jet as before but for them; \"hudcorners 1\" shows them",
               good && rest == 0 && corners == 0 && menus == 0 && jets == 0 && g_stateLost == lostBefore, "%sthe rest %d pixels off, hudcorners 1 %d, the pause menu %d, the jet %d; state lost %d", said.c_str(),
               rest, corners, menus, jets, g_stateLost - lostBefore);
    }
    {
        // The game's words: turned 5 degrees about the level, the corner panels 15 (BlockOf's). The tip's box, then its mask, flat, then its text, wider than the mask.
        const auto words = [](std::array<float, 28> b) {
            b[10] = -0.393f;
            return b;
        };
        const auto cardAt = words(BlockOf(10, 190, 930, 950, -0.98f, -0.88f, -1, kMap)), boxAt = words(BlockOf(1690, 1960, 905, 912, 0.72f, -0.82f, 1, kMarker)),
                   cutAt = BlockOf(1700, 1900, 900, 960, 0.80f, -0.86f, 0, kBlack, 0.0f), tipAt = words(BlockOf(1600, 1990, 920, 940, 0.74f, -0.86f, 1, kPrompt)),
                   qteAt = BlockOf(980, 1020, 850, 880, 0.0f, -0.73f, 0, kOrange);
        const HudPiece card = piece(cardAt, g_block.text, g_block.letters.view), box = piece(boxAt, g_block.backdrop, panels.view),
                       cut = piece(cutAt, g_block.mask, g_block.letters.view, HudPiece::kMask, 2), tip = piece(tipAt, g_block.text, g_block.letters.view, HudPiece::kMasked, 2),
                       qte = piece(qteAt, g_block.text, g_block.letters.view);
        const std::vector<HudPiece> all{ammo, box, cut, tip, card, ammo, qte};
        const hudplace::Words none;
        const hudplace::Spot cardSpot = hudplace::SpotOf(none, hudplace::kCard), tipSpot = hudplace::SpotOf(none, hudplace::kTips);
        float c[2][4], m[2][4], t[2][4];
        lands(hudplace::OnPanel(cardSpot, cardSpot.size), shift, cardAt, c);
        lands(hudplace::OnPanel(tipSpot, tipSpot.size), shift, cutAt, m), lands(hudplace::OnPanel(tipSpot, tipSpot.size), shift, tipAt, t);
        hudplace::Play scene, waits, jet, foot;
        scene.scene = true, waits.scene = waits.qte = true, jet.jet = true, foot.tagsRead = foot.onFoot = true;
        const struct {
            const char* what;
            HudFrame f;
            hudplace::Play play;
            bool prompt;
        } rows[] = {{"on foot", HudFrame{}, foot, true}, {"in a seat, no tag read", HudFrame{}, {}, false}, {"hurt", HudFrame{0}, foot, true}, {"a scene", HudFrame{}, scene, false},
                    {"a scene, a button waited for", HudFrame{}, waits, true}};
        const int lostBefore = g_stateLost;
        std::string said;
        bool good = true;
        overlay::SetKeepOrange(true);
        for (const auto& r : rows) {
            const PlaceRun a = RunPlace(g, h, s, r.f, all, none, true, r.play);
            bool ok = Find(a.picture, kAmmo, 0, kWidth).count == 0 && a.took == 7;
            for (int e = 0; e < 2; ++e) {
                const int x = e * int(kEye);
                const Box q = Find(a.picture, kMap, x, x + int(kEye)), p = Find(a.picture, kPrompt, x, x + int(kEye)), o = Find(a.picture, kOrange, x, x + int(kEye));
                ok = ok && Close(q, c[e][0], c[e][1], c[e][2], c[e][3]) && Close(p, m[e][0], m[e][1], t[e][2], t[e][3]) && o.count > 0 &&
                     (0.5f * float(o.top + o.bottom) < 700.0f) == r.prompt;  // (its layout's own place is 865 down)
                if (!e)
                    said += (said.empty() ? "" : "; ") + std::string(r.what) + (ok ? " as it should be" : " card " + Say(q) + ", tip " + Say(p) + ", button " + Say(o));
            }
            good = good && ok;
        }
        const PlaceRun jetNow = RunPlace(g, h, s, HudFrame{}, all, none, true, jet), jetWas = RunPlace(g, h, s, HudFrame{}, {box, cut, tip, card, qte}, off, true, jet);
        overlay::SetKeepOrange(false);
        int jets = 0;
        Differ(jetNow.picture, jetWas.picture, jets);
        Report("o37d", "no line at all: a name card, and a tip cut by its own mask, on their panels in both eyes, the ammo beside them left out; a quick-time prompt in a scene only while one waits; the jet as before but for the ammo",
               good && jets == 0 && g_stateLost == lostBefore, "%s; the jet %d pixels off; state lost %d", said.c_str(), jets, g_stateLost - lostBefore);
    }
    {
        // The game's own scissor rectangle: the ammo's right half cut away.
        const D3D11_RECT half{0, 0, 1950, 1000};
        HudPiece cut = ammo;
        cut.cut = &half;
        const PlaceRun r = RunPlace(g, h, s, HudFrame{}, {cut}, on);
        float a[2][4];
        lands(hudplace::OnPanel(ammoSpot, ammoSpot.size), shift, ammoAt, a);
        const Box l = Find(r.picture, kAmmo, 0, kEye), rr = Find(r.picture, kAmmo, kEye, kWidth);
        Report("o37a", "a scissor rectangle of the game's cuts it where it cut it",
               Close(l, a[0][0], 0.5f * (a[0][0] + a[0][1]), a[0][2], a[0][3]) && Close(rr, a[1][0], 0.5f * (a[1][0] + a[1][1]), a[1][2], a[1][3]), "%s and %s, whole %.0f-%.0f", Say(l).c_str(),
               Say(rr).c_str(), a[0][0], a[0][1]);
    }
    {
        // The world: the head at (10, 1.7, 20) turned 30 degrees left, a thing 5 m ahead of it and 1 m to its right.
        const float yaw = 30.0f * hudplace::kDegree, sy = std::sin(yaw), cy = std::cos(yaw);
        views::BuiltCameras& cam = test::g_cameras;
        cam = {};
        const float rows[9] = {cy, 0, -sy, 0, 1, 0, sy, 0, cy}, eye[3] = {10.0f, 1.7f, 20.0f};
        std::memcpy(cam.headRows, rows, sizeof(rows)), std::memcpy(cam.gameRows, rows, sizeof(rows));
        std::memcpy(cam.headEye, eye, sizeof(eye)), std::memcpy(cam.gameEye, eye, sizeof(eye));
        cam.gameFov = cam.eyeFov = test::g_fov, cam.gameAspect = cam.eyeAspect = 1.0f;
        test::g_haveCameras = true;
        const auto tag = [&](float right, float up, float ahead) {
            hudplace::Tag t;
            for (int k = 0; k < 3; ++k)
                t.p[k] = eye[k] + right * rows[k] + up * rows[3 + k] - ahead * rows[6 + k];
            t.n0[0] = t.n1[0] = 0.315f, t.n0[1] = t.n1[1] = 0.388f;
            t.id = 1;
            return t;
        };
        hudplace::Play read;
        read.tagsRead = read.onFoot = true;
        const auto run = [&](const hudplace::Tag& t) {
            g_tagNow = &t;
            const PlaceRun r = RunPlace(g, h, s, HudFrame{}, {marker}, on, true, read);
            g_tagNow = nullptr;
            return r;
        };
        const PlaceRun beside = run(tag(1.0f, 0.2f, 5.0f));
        const float f = 500.0f / std::tan(0.5f * test::g_fov), k = 0.6f * float(kEye) / hudplace::kMeasuredEye;
        const Box l = Find(beside.picture, kMarker, 0, kEye), r = Find(beside.picture, kMarker, kEye, kWidth);
        // The marker's rectangle is 10 px each way about its origin (1315, 306); drawn k times that about where each eye sees the thing.
        const float wantL = 500.0f + f * 1.032f / 5.0f, wantR = 1500.0f + f * 0.968f / 5.0f, wantY = 500.0f - f * 0.2f / 5.0f;
        const auto middle = [](const Box& b) { return 0.5f * float(b.left + b.right); };
        const bool there = l.count && r.count && std::fabs(middle(l) - wantL) <= 1.0f && std::fabs(middle(r) - wantR) <= 1.0f && std::fabs(0.5f * float(l.top + l.bottom) - wantY) <= 1.0f &&
                           std::fabs(float(l.right - l.left) - 20.0f * k) <= 1.5f && std::fabs(float(l.bottom - l.top) - 20.0f * k) <= 1.5f;
        Sleep(130);  // (the tag's gone: none this moment)
        const PlaceRun lost = RunPlace(g, h, s, HudFrame{}, {marker}, on, true, read);
        const Box ll = Find(lost.picture, kMarker, 0, kEye);
        const bool layout = ll.count && std::fabs(middle(ll) - 657.5f) <= 1.5f && std::fabs(0.5f * float(ll.top + ll.bottom) - 306.0f) <= 1.5f;
        const PlaceRun back = run(tag(-3.0f, 0.0f, -10.0f));
        const Box bl = Find(back.picture, kMarker, 0, kEye), br = Find(back.picture, kMarker, kEye, kWidth);
        const float out = std::fmin(hudplace::Words{}.edgeDeg, 0.5f * test::g_fov / hudplace::kDegree - hudplace::kEdgeRoom) * hudplace::kDegree;  // (four degrees inside the picture)
        const float edge = 500.0f - f * std::tan(out), share = f * 0.032f / (std::sqrt(109.0f) * std::cos(out));
        const bool held = bl.count && br.count && std::fabs(middle(bl) - (edge + share)) <= 1.5f && std::fabs(middle(br) - float(kEye) - (edge - share)) <= 1.5f;
        Report("o37b",
               "a marker of the world with its tag read, where each eye sees its thing 5 m away; with none read, where the layout has it; one behind to the left, at the view's edge, "
               "as far away as it is",
               there && layout && held, "%s and %s, wanted about %.1f and %.1f x %.1f; no tag %s; behind %s and %s, wanted about %.1f", Say(l).c_str(), Say(r).c_str(), wantL, wantR, wantY,
               Say(ll).c_str(), Say(bl).c_str(), Say(br).c_str(), edge);
        test::g_haveCameras = false;
    }
    {
        // An enemy's orange marker right beside the panel: a piece of the HUD left where the layout has it (its constants not seen). The panel is the box
        // from 0.84 of the layout to its edge, its inner side a little left of the piece drawn here.
        float a[2][4];
        lands(hudplace::OnPanel(ammoSpot, ammoSpot.size), shift, ammoAt, a);
        const float inner = a[0][0] - (0.915f - 0.84f) * ammoSpot.size * float(kEye), x = 2.0f * std::round(inner - 28.0f), y = std::round(a[0][2]);
        const HudPiece orange{x, x + 16.0f, y, y + 8.0f, kOrange};
        const PlaceRun alone = RunPlace(g, h, s, HudFrame{}, {ammo}, on), both = RunPlace(g, h, s, HudFrame{}, {ammo, orange}, on);
        overlay::SetKeepOrange(true);
        const PlaceRun kept = RunPlace(g, h, s, HudFrame{}, {ammo, orange}, on);
        overlay::SetKeepOrange(false);
        const int left = Find(both.picture, kOrange, 0, kWidth).count, was = Find(kept.picture, kOrange, 0, kWidth).count;
        const int l0 = Find(alone.picture, kAmmo, 0, kWidth).count, l1 = Find(both.picture, kAmmo, 0, kWidth).count;
        Report("o38", "an orange marker 20 px from the ammo's panel taken off in both eyes, the panel whole", left == 0 && was == 2 * 8 * 8 && l0 > 0 && l1 == l0, "%d orange pixels left of %d; the panel %d of %d",
               left, was, l1, l0);
    }
    {
        // A vehicle's triangle, its quad marked as nametagsrun.cpp marks it: 20 x 12 px of the layout round the tag's point, the vehicle 9 degrees right and 60 m off.
        test::g_cameras = {};
        test::g_cameras.headRows[0] = test::g_cameras.headRows[4] = test::g_cameras.headRows[8] = 1.0f;
        test::g_haveCameras = true;
        nametags::Tag t;
        t.p[0] = 9.5f, t.p[1] = 3.0f, t.p[2] = -60.0f, t.n0[0] = 0.4f, t.n0[1] = 0.3f, t.kind = nametags::Kind::kVehicle, t.at = GetTickCount();
        auto quadAt = BlockOf(1390, 1410, 344, 356, 0.0f, 0.0f, 0, kOrange);
        quadAt[4] = quadAt[9] = 1.0f;
        for (int i = 20; i < 24; ++i)
            quadAt[i] *= 0.01f;  // (corners in the layout itself, the matrix one: a flat quad of the game's)
        const HudPiece quad = piece(quadAt, g_block.icon, panels.view);
        const auto shown = [&](bool names) {
            t.at = GetTickCount();
            quadAt[14] = nametags::MarkValue(nametags::g_board.Put(t));
            nametags::g_shown.store(names), nametags::g_orange.store(names);
            PlaceRun r = RunPlace(g, h, s, HudFrame{}, {ammo, quad}, on);
            for (int again = 0; again < 20 && GetTickCount() - t.at > 60; ++again) {  // (on a busy machine the tag was too old by the time it was drawn, and rightly left out: a fresh one)
                t.at = GetTickCount();
                quadAt[14] = nametags::MarkValue(nametags::g_board.Put(t));
                r = RunPlace(g, h, s, HudFrame{}, {ammo, quad}, on);
            }
            nametags::g_shown.store(false), nametags::g_orange.store(false);
            return r;
        };
        const PlaceRun with = shown(true), without = shown(false);
        std::string said;
        bool good = true;
        const float half = 0.5f * float(kEye), scale = half / std::tan(0.5f * test::g_fov), small_ = float(kEye) / 2400.0f;  // (small_: as large an angle as in the 2400 px eye it was measured in)
        for (int e = 0; e < 2; ++e) {
            const Box b = Find(with.picture, kOrange, e * int(kEye), (e + 1) * int(kEye));
            const float x = e * float(kEye) + half + scale * (t.p[0] - test::g_offsets[e]) / 60.0f, y = half - scale * t.p[1] / 60.0f;
            good = good && b.count > 0 && std::fabs(0.5f * (b.left + b.right) - x) <= 1.0f && std::fabs(0.5f * (b.top + b.bottom) - y) <= 1.0f && std::fabs(b.right - b.left - 20 * small_) <= 1.0f && std::fabs(b.bottom - b.top - 12 * small_) <= 1.0f;
            said += Say(b) + " wanted round " + std::to_string(int(std::lround(x))) + "," + std::to_string(int(std::lround(y))) + "; ";
        }
        const int left = Find(without.picture, kOrange, 0, kWidth).count;
        Report("o38b", "an enemy vehicle's triangle over its vehicle in both eyes, its orange left, as large as the game has it; the names off: no orange", good && left == 0, "%s%d orange pixels without", said.c_str(), left);
        test::g_haveCameras = false;
    }
    {
        // What it costs beside "hudeye 1": 80 draws, the drawing itself left out.
        const auto frame = [&](const hudplace::Words& w) {
            overlay::SetHudEye(1);
            hudplace::SetWords(w);
            double best = 1e9;
            for (int i = 0; i < 25; ++i) {
                const D3D11_VIEWPORT window{0.0f, 0.0f, float(kWidth), float(kEye), 0.0f, 1.0f};
                RunHud(g, h, s, HudFrame{}, {});  // (NewFrame)
                g.ctx->RSSetViewports(1, &window);
                g.ctx->RSSetState(nullptr);
                g.ctx->OMSetRenderTargets(1, &g.rtv, nullptr);
                g.ctx->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
                g.ctx->OMSetDepthStencilState(h.flat, 0);
                for (int e = 0; e < 2; ++e) {
                    SetQuad(g, s.picture, h.own.view, -1.0f, 0.0f, 1.0f, -1.0f, kLeftPicture, 1.0f);
                    if (!overlay::Draw(g.ctx, 6, [&] { g.ctx->Draw(6, 0); }))
                        g.ctx->Draw(6, 0);
                }
                g.ctx->OMSetBlendState(h.alpha, nullptr, 0xFFFFFFFF);
                SetBlockNow(g, g_block.icon, panels.view, ammoAt.data());
                const double from = owntime::Micros();
                for (int d = 0; d < 80; ++d) {
                    if (hudplace::On())
                        hudplace::NoteUpload(g_block.constants, (d < 60 ? ammoAt : markerAt).data(), kBlockFloats * 4, true);
                    overlay::Draw(g.ctx, 6, [] {}, true);
                }
                best = std::min(best, (owntime::Micros() - from) / 1000.0);
                g.ctx->Flush();
                overlay::NewFrame();
            }
            hudplace::SetWords(kOff);
            overlay::SetHudEye(0);
            return best;
        };
        const double before = frame(off), now = frame(on);
        Report("o39", "80 placed draws take under 0.1 ms a frame more than \"hudeye 1\" takes for them (the best of 25)", now - before < 0.1, "%.3f ms, %.3f before", now, before);
    }
    test::g_fov = fovWas;
    g_setBlock = nullptr;
    for (Sheet* sh : {&panels, &g_block.arrow, &g_block.stroke, &g_block.letters})
        Drop(*sh);
    for (IUnknown* u : {static_cast<IUnknown*>(g_block.vs), static_cast<IUnknown*>(g_block.icon), static_cast<IUnknown*>(g_block.mask), static_cast<IUnknown*>(g_block.text),
                        static_cast<IUnknown*>(g_block.backdrop), static_cast<IUnknown*>(g_block.constants)})
        u->Release();
    Defaults();
}
