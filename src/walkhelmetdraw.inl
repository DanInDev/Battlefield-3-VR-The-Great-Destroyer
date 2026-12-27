// skin.cpp's side of the pilot's helmet in her arm on the way to her jet (weapon.txt "walkhelmet": walkhelmet.h, walkhelmetrun.h): included once, right after
// toygrabdraw.inl. Her right arm drawn as the mod holds it, in each of her draws of every pass; right after her sleeves' colour draw and her body's depth draw the
// helmet, in each eye with that pass's own view: its mesh from the player's own files (ownmag::kPilotHelmet), its shaders, pictures and states those of another
// pilot's gear as the game draws it in the same pass (the same two materials), its light her arms' own there if their shaders read it alike (the log says). In the shadow maps
// its own depth mesh after her body's, by that draw's own state. The game's own helmet of hers left out while the mod's goes over to its place. With the word off: one
// relaxed read for a draw of her counts. And her throat closed ("hercollar") after her suit's draw and her body's depth.

constexpr uint32_t kWalkHelmetKind = 0x57480000u, kWalkLookKind = 0x57480010u;  // (a gun's kind is its body's index count, never these; +1 the gear with the helmet carried)
constexpr int kWalkBodyDepth = 3;  // pilotarms::kDraws' whole body's depth pass
static_assert(pilotarms::kDraws[kWalkBodyDepth].count == 37773);

std::mutex g_walkMutex;  // of these:
walkhelmet::Walk g_walk;
uint32_t g_walkFrame = 0xFFFFFF00u;  // the picture it was last stepped for
float g_walkHand[12] = {};           // her hand from her chest then, as the game has them
bool g_walkLook = false;             // its draws made (Adopt)
const walkhelmet::Look* g_walkFrom = nullptr;  // ... from whose
uint64_t g_walkLookAt = 0, g_walkLookFirst = 0, g_walkAskedAt = 0;
ID3D11DepthStencilState* g_walkDepth = nullptr;  // how her own depth draw tests and writes (referenced)
UINT g_walkDepthRef = 0;
hostrules::Pass g_walkColourPass;
bool g_walkSaidWhy = false;          // the reason it isn't drawn said in this walk
const char* g_walkLookNo = "no other pilot's gear drawn to take its look from";  // ... while there's no look of it
uint32_t g_walkDraws[2] = {};        // the depth pass's, the colour pass's
bool g_walkSaidDraw[2] = {}, g_walkSaidNone[2] = {};
bool g_walkShadow = false;           // it was drawn in a shadow map on this walk
uint64_t g_walkGivesAt = 0;
std::atomic<uint32_t> g_walkArmsPass{0};  // the kind of pass her sleeves' colour is drawn in
std::atomic<uint64_t> g_walkSeen{0};      // GetTickCount64 she was last on that walk

// Its mesh: read on a thread of its own, never in a draw; again every 2 s while the mod may still be cutting it in this very start (as the MP7's magazine).
std::atomic<int> g_walkMeshState{kOwnMagNotRead};
std::atomic<ULONGLONG> g_walkMeshAt{0};
std::atomic<bool> g_walkMeshLast{false};
std::mutex g_walkMeshMutex;  // of these:
std::vector<uint8_t> g_walkVertices, g_walkIndices;
std::string g_walkMeshSaid;
ID3D11Buffer* g_walkBuffers[2] = {};
bool g_walkSwapped = false;  // ... laid for that look

DWORD WINAPI ReadWalkHelmet(LPVOID) {
    std::vector<uint8_t> vertices, indices;
    std::string said;
    const bool there = soundmake::Part(ownmag::kPilotHelmet, vertices, indices, said) || partsdir::Load(BesideDll(L"sounds"), ownmag::kPilotHelmet, vertices, indices, said);
    {
        std::lock_guard lock(g_walkMeshMutex);
        g_walkVertices.swap(vertices), g_walkIndices.swap(indices), g_walkMeshSaid.swap(said);
    }
    g_walkMeshState.store(there ? kOwnMagRead : kOwnMagMissing);
    return 0;
}
void WantWalkHelmet() {
    int state = g_walkMeshState.load(std::memory_order_relaxed);
    const ULONGLONG now = GetTickCount64();
    if (state != kOwnMagNotRead &&
        !(state == kOwnMagMissing && !g_walkMeshLast.load(std::memory_order_relaxed) && now - g_walkMeshAt.load(std::memory_order_relaxed) >= 2000))
        return;
    if (!g_walkMeshState.compare_exchange_strong(state, kOwnMagReading))
        return;
    g_walkMeshAt.store(now, std::memory_order_relaxed);
    g_walkMeshLast.store(!sounds::PartsMaking(), std::memory_order_relaxed);
    if (HANDLE thread = CreateThread(nullptr, 0, ReadWalkHelmet, nullptr, 0, nullptr))
        CloseHandle(thread);
    else
        g_walkMeshLast.store(false, std::memory_order_relaxed), g_walkMeshState.store(kOwnMagMissing);
}
bool WalkHelmetBuffers(ID3D11DeviceContext* ctx, bool swapped, ID3D11Buffer** buffers) {
    const int state = g_walkMeshState.load();
    if (state != kOwnMagRead && state != kOwnMagReady)
        return false;
    std::lock_guard lock(g_walkMeshMutex);
    if (!g_walkBuffers[0] || g_walkSwapped != swapped) {
        for (ID3D11Buffer*& b : g_walkBuffers)
            if (b)
                b->Release(), b = nullptr;
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        const HRESULT made = ownmagdraw::Make(device, walkhelmet::Laid(g_walkVertices, swapped), g_walkIndices, g_walkBuffers);
        if (device)
            device->Release();
        g_walkSwapped = swapped;
        if (FAILED(made)) {
            char code[80];
            std::snprintf(code, sizeof(code), "the graphics card's driver refused its buffers (0x%08lX)", static_cast<unsigned long>(made));
            g_walkMeshSaid = code;
        }
        g_walkMeshState.store(SUCCEEDED(made) ? kOwnMagReady : kOwnMagRefused);
    }
    buffers[0] = g_walkBuffers[0], buffers[1] = g_walkBuffers[1];
    return buffers[0] && buffers[1];
}

// Its draws made from the other pilot's as kept: his shaders, pictures and states, the helmet's own mesh; and for the depth pass the same without their colour, as
// her own depth draw tests and writes. (Under g_walkMutex.)
bool MakeWalkHelmet(ID3D11DeviceContext* ctx, uint32_t from, const walkhelmet::Look& look, uint64_t now) {
    ID3D11Buffer* mesh[2] = {};
    if (!g_walkDepth || !WalkHelmetBuffers(ctx, look.swapped, mesh))
        return false;
    gunhost::MadeDraw kept[4], made[8];
    const int n = gunhost::TakeOwn(from, kept, 4);
    int m = 0;
    bool shell = false;
    for (int i = 0; i < n; ++i) {
        const walkhelmet::Look* l = walkhelmet::LookOf(kept[i].count, kept[i].start);
        if (!l || !kept[i].pass.colour || kept[i].stride[0] != ownmag::kPilotHelmet.section[l->section].stride)
            continue;
        const ownmag::Section& s = ownmag::kPilotHelmet.section[l->section];
        gunhost::MadeDraw& c = made[m++];
        c = kept[i];  // (its pointers lent: Adopt references what it takes)
        c.count = s.count, c.start = s.start, c.base = 0;
        c.ib = mesh[1], c.ibFormat = DXGI_FORMAT_R16_UINT, c.ibOffset = 0;
        c.vb[0] = mesh[0], c.stride[0] = s.stride, c.offset[0] = s.vertexOffset;
        gunhost::MadeDraw& d = made[m++];
        d = c;
        d.pass = hostrules::Pass{};
        d.ps = nullptr;
        d.depth = g_walkDepth, d.stencilRef = g_walkDepthRef;
        shell = shell || l->section == ownmag::kMagazine;
    }
    bool done = false;
    if (shell) {
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        done = device && gunhost::Adopt(kWalkHelmetKind, device, made, m, now);
        if (device)
            device->Release();
    }
    for (int i = 0; i < n; ++i)
        gunhost::LetGo(kept[i]);
    return done;
}

// Another pilot's gear as the game draws it in the pass her sleeves are in: its look kept, and again while she carries hers (its pictures stream in).
void WalkHelmetLook(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, bool instanced) {
    const walkhelmet::Look* const look = walkhelmet::LookOf(count, start);
    if (!look || base != 0 || !walkhelmetrun::On())
        return;
    const uint64_t now = GetTickCount64();
    const uint32_t arms = g_walkArmsPass.load(std::memory_order_relaxed);
    const Upload& u = t_upload;
    if (!arms || now - g_walkSeen.load(std::memory_order_relaxed) > 2000)
        return;
    UINT ib = 0, vb = 0;
    BuffersOf(ctx, ib, vb);
    if (!walkhelmet::Sizes(*look, ib, vb)) {
        std::lock_guard lock(g_walkMutex);
        g_walkLookNo = "another pilot's gear comes with other buffers than its mesh's";
        return;
    }
    const bool own = !instanced && u.bytes.size() == kGloveUploadSize && u.resource && BoundSlot(ctx, u.resource) >= 0;
    const bool pass = gunhost::PassNow(ctx) == arms;
    std::lock_guard lock(g_walkMutex);
    if (!own || !pass) {
        g_walkLookNo = instanced ? "another pilot's gear comes by DrawIndexedInstanced" : !own ? "another pilot's gear comes with constants that aren't the last sent" : "another pilot's gear isn't drawn in her sleeves' pass";
        return;
    }
    if (g_walk.way > 0.0f || g_walk.phase == walkhelmet::Phase::kOver || (g_walkFrom && g_walkFrom->ib != look->ib))
        return;
    const uint32_t kind = kWalkLookKind + (look->swapped ? 1u : 0u);
    gunhost::KeepAsDrawn(ctx, HostFns(which), kind, count, start, base, u.resource, u.bytes.data(), static_cast<UINT>(u.bytes.size()), now);
    const int kept = gunhost::Own(kind).colour;
    if (kept && !g_walkLookFirst)
        g_walkLookFirst = now;
    if (!kept || (kept < 2 && now - g_walkLookFirst < 500) || (g_walkLook && now - g_walkLookAt < gunhost::kRefreshMs))
        return;
    g_walkLookAt = now;
    if (MakeWalkHelmet(ctx, kind, *look, now)) {
        if (!g_walkLook)
            Log("Walk helmet: its look taken from another pilot's gear (%u indices, buffers of %u and %u bytes, %d of its 2 materials in her sleeves' pass)", look->swapped ? 21282u : 20676u, ib, vb, kept);
        g_walkLook = true, g_walkFrom = look;
        walkhelmetrun::g_all.store(false, std::memory_order_relaxed);
    }
}

// Every other draw of the game's, as it sends it: another pilot's gear, or her own helmet. True: left out.
bool WalkHelmetGames(ID3D11DeviceContext* ctx, UINT count, UINT start);
bool WalkHelmetSees(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, bool instanced) {
    WalkHelmetLook(which, ctx, count, start, base, instanced);
    return WalkHelmetGames(ctx, count, start);
}

// The game's own helmet drawn: the sign for the mod's to go over to its place. Left out of the picture meanwhile, and of the shadow maps if the mod's is in them (else its shadow stays).
bool WalkHelmetGames(ID3D11DeviceContext* ctx, UINT count, UINT start) {
    if (!walkhelmet::GamesOwn(count, start) || !walkhelmetrun::On())
        return false;
    UINT ib = 0, vb = 0;
    BuffersOf(ctx, ib, vb);
    if (!walkhelmet::GamesOwnSizes(ib, vb))
        return false;
    const uint32_t frame = g_frameSerial.load(std::memory_order_relaxed);
    std::lock_guard lock(g_walkMutex);
    g_walk.GamesDrawn(GetTickCount64());
    if (!g_walk.Hides(frame != g_walkFrame))
        return false;
    hostrules::Pass pass;
    return gunhost::PassNow(ctx, &pass) && ((pass.width == g_walkColourPass.width && pass.height == g_walkColourPass.height) || (g_walkShadow && !pass.colour));
}

void SayWalkHelmet(walkhelmet::Event e, const float* hand, uint64_t now) {  // (under g_walkMutex)
    using E = walkhelmet::Event;
    const float turn = walkhelmet::Degrees(walkhelmet::kWalkHand, hand), put = walkhelmet::Degrees(walkhelmet::kPutHand, hand);
    const double s = (now - g_walkGivesAt) / 1000.0;
    switch (e) {
    case E::kBegins: Log("Walk helmet: in her arm from now on, her walk to the jet (her hand %.0f degrees from the walk's middle, %.0f from where she puts it on)", turn, put); break;
    case E::kGives: Log("Walk helmet: %s (her hand %.0f degrees from where she puts it on): her arm and the helmet go over to the game's hold, its own left out meanwhile", g_walk.GamesNow(now) ? "the game's own is shown" : "she begins to put it on", put); break;
    case E::kThere: Log("Walk helmet: at the game's hold %.2f s later (her hand %.1f degrees from the clip's)", s, put); break;
    case E::kGames: Log("Walk helmet: the game's own alone from this picture on, %.2f s after the change began (%u colour and %u depth draws of the mod's on this walk)", s, g_walkDraws[1], g_walkDraws[0]); break;
    case E::kLost: Log("Walk helmet: put away: her hand has left the walk (%.0f degrees from its middle, %.0f from where she puts it on, for %.1f s)", turn, put, walkhelmet::kLostMs / 1000.0); break;
    case E::kNever: Log("Walk helmet: put away: the game's own didn't come while her arm was where she puts it on (%.0f degrees off now, %.2f s)", put, s); break;
    default: break;
    }
    if (e == E::kGives)
        g_walkGivesAt = now;
    if (e == E::kBegins) {
        g_walkShadow = false;
        for (int i = 0; i < 2; ++i)
            g_walkDraws[i] = 0, g_walkSaidDraw[i] = g_walkSaidNone[i] = false;
    } else if (e == E::kGames || e == E::kNever) {  // over: nothing of it kept
        gunhost::Forget(kWalkHelmetKind), gunhost::Forget(kWalkLookKind), gunhost::Forget(kWalkLookKind + 1);
        g_walkLook = false, g_walkFrom = nullptr, g_walkLookFirst = 0, g_walkAskedAt = 0, g_walkSaidWhy = false;
    }
}

// It in a shadow map, right after her body's draw there: its own depth mesh by that draw's shader and state, its bones in place of hers (the block a copy, its rest as sent).
void WalkHelmetShadow(int which, ID3D11DeviceContext* ctx, const float* bones, std::vector<uint8_t>& block, const hostrules::Pass& pass) {
    const ownmag::Section& s = ownmag::kPilotHelmet.section[ownmag::kDepth];
    ID3D11Buffer* mesh[2] = {};
    const ownmagdraw::Stream hers(ctx);
    if (!hers.Takes(s) || !WalkHelmetBuffers(ctx, g_walkSwapped, mesh))
        return;
    hers.Bind(mesh, s);
    walkhelmet::ShellPalette(bones, reinterpret_cast<float*>(block.data()));
    if (!DrawWithPalette(which, ctx, s.count, s.start, 0, t_upload.resource, block.data(), kGloveUploadSize))
        return;
    std::lock_guard lock(g_walkMutex);
    if (!g_walkShadow)
        Log("Walk helmet: in her shadow too (a shadow map of %ux%u)", pass.width, pass.height);
    g_walkShadow = true;
}

// One of her own arms' draws. True: drawn here, her arm as the mod holds it, and the helmet after it. False: as the game sends it.
bool WalkHelmetArms(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, int section) {
    if (!walkhelmetrun::On() || mountseat::Jet() != jetseat::Kind::kNone)
        return false;
    const uint64_t now = GetTickCount64();
    walkhelmetrun::g_armsAt.store(now, std::memory_order_relaxed);
    const Upload& u = t_upload;
    if (!u.resource || u.bytes.size() != kGloveUploadSize || BoundSlot(ctx, u.resource) < 0)
        return false;
    const pilotarms::Draw& d = pilotarms::kDraws[section];
    hostrules::Pass pass;
    const uint32_t hash = gunhost::PassNow(ctx, &pass);
    if (!hash)
        return false;
    ID3D11DepthStencilState* test = nullptr;
    UINT stencil = 0;
    ctx->OMGetDepthStencilState(&test, &stencil);
    const uint32_t frame = g_frameSerial.load(std::memory_order_relaxed);
    float hand[12], over = 0.0f;
    bool shown = false, sameSize = false, shadow = false;
    {
        std::lock_guard lock(g_walkMutex);
        if (section == pilotarms::kGloves && pass.colour) {
            g_walkColourPass = pass;
            g_walkArmsPass.store(hash, std::memory_order_relaxed);
        }
        sameSize = g_walkColourPass.colour && (pass.colour ? hostrules::SamePass(pass, g_walkColourPass) : hostrules::DepthOfColour(g_walkColourPass, pass));
        if (section == kWalkBodyDepth && sameSize && test && test != g_walkDepth) {
            if (g_walkDepth)
                g_walkDepth->Release();
            g_walkDepth = test, g_walkDepth->AddRef();
        }
        if (section == kWalkBodyDepth && sameSize)
            g_walkDepthRef = stencil;
        shadow = section == kWalkBodyDepth && !sameSize && !pass.colour && g_walkColourPass.colour;
        if (frame != g_walkFrame && walkhelmet::HandOf(d, reinterpret_cast<const float*>(u.bytes.data()), hand)) {
            g_walkFrame = frame;
            std::memcpy(g_walkHand, hand, sizeof(hand));
            const walkhelmet::Event e = g_walk.Step(now, hand, g_walkLook, SeatSeconds());
            if (e != walkhelmet::Event::kNone)
                SayWalkHelmet(e, hand, now);
            const bool walks = g_walk.seen == now;
            if (walks) {
                g_walkSeen.store(now, std::memory_order_relaxed);
                WantWalkHelmet();
                if (!g_walkAskedAt && g_walk.phase != walkhelmet::Phase::kOver)
                    g_walkAskedAt = now;
            }
            // Everyone's bones whole while a look is still wanted (none is once the change has begun), or when her own aren't near the arms' space's origin.
            walkhelmetrun::g_all.store(!MayBeOwn(u.bytes.data()) || (walks && g_walk.way <= 0.0f && g_walk.phase != walkhelmet::Phase::kOver && (!g_walkLook || now - g_walkLookAt > gunhost::kRefreshMs)),
                                       std::memory_order_relaxed);
            if (walks && !g_walk.Shown() && g_walk.phase != walkhelmet::Phase::kOver && !g_walkSaidWhy && now - g_walkAskedAt > 3000) {
                g_walkSaidWhy = true;
                std::string mesh;
                {
                    std::lock_guard meshLock(g_walkMeshMutex);
                    mesh = g_walkMeshSaid;
                }
                const int state = g_walkMeshState.load();
                Log("Walk helmet: her arm stays empty, as the game has it: %s%s", state != kOwnMagRead && state != kOwnMagReady ? "its mesh isn't to be had: " : !g_walkDepth
                        ? "her own body's depth pass not seen" : !g_walkLookFirst ? g_walkLookNo : "its draws couldn't be made from the other pilot's",
                    state != kOwnMagRead && state != kOwnMagReady ? mesh.c_str() : "");
            }
        }
        shown = g_walk.Shown() && frame - g_walkFrame <= 1;
        over = g_walk.Over();
        std::memcpy(hand, g_walkHand, sizeof(hand));
    }
    if (test)
        test->Release();
    if (!shown)
        return false;
    thread_local std::vector<uint8_t> t_walk;
    t_walk = u.bytes;
    float drawn[12] = {};
    const bool held = walkhelmet::HoldArm(d, reinterpret_cast<float*>(t_walk.data()), hand, over, drawn);
    if (!held)
        return false;
    if (over >= 1.0f || !DrawWithPalette(which, ctx, count, start, base, u.resource, t_walk.data(), kGloveUploadSize))
        g_origDrawIndexed[which](ctx, count, start, base);
    float bones[walkhelmet::kHelmet * 12];
    if (shadow) {
        walkhelmet::HelmetBones(drawn, over, bones);
        WalkHelmetShadow(which, ctx, bones, t_walk, pass);
    }
    if (!sameSize || !(section == pilotarms::kGloves ? pass.colour : section == kWalkBodyDepth))
        return true;
    walkhelmet::HelmetBones(drawn, over, bones);
    gunhost::Fns fns = HostFns(which);
    fns.stencilRef = static_cast<int>(stencil);  // (hers there)
    fns.light = &lightblock::Same;
    const gunhost::HostOut out = gunhost::HostBones(ctx, fns, kWalkHelmetKind, bones, walkhelmet::kHelmet, false, now, -1, frame);
    std::lock_guard lock(g_walkMutex);
    const int colour = pass.colour ? 1 : 0;
    g_walkDraws[colour] += static_cast<uint32_t>(out.draws);
    if (out.draws && !g_walkSaidDraw[colour]) {
        g_walkSaidDraw[colour] = true;
        Log("Walk helmet: drawn in her %s pass, %ux%u: %d draws after hers, stencil %d%s", colour ? "colour" : "depth", pass.width, pass.height, out.draws, out.stencil >= 0 ? out.stencil : static_cast<int>(stencil),
            colour ? out.ownLight ? ", in her arms' own light" : ", in the light its look was taken in (its shader reads the light in another block than her arms')" : "");
    } else if (!out.draws && !g_walkSaidNone[colour]) {
        g_walkSaidNone[colour] = true;
        Log("Walk helmet: not drawn in her %s pass: %s", colour ? "colour" : "depth", out.why);
    }
    return true;
}

// One of the pilot's own arms' draws, not on the player's hands (DrawPilotArms): her walk's as above; and in every scene of the game's with them her throat closed after her suit's and
// her body's depth draw, its bones hers as sent (none of them her arm's). True: drawn here.
bool WalkPilot(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, int section) {
    const bool drawn = WalkHelmetArms(which, ctx, count, start, base, section);
    if ((section != 0 && section != kWalkBodyDepth) || !walkhelmetrun::CollarOn())
        return drawn;
    const Upload& u = t_upload;
    if (!u.resource || BoundSlot(ctx, u.resource) < 0)
        return drawn;
    if (!drawn)
        g_origDrawIndexed[which](ctx, count, start, base);
    if (const jetwhole::LidBound lid(ctx, section, g_frameSerial.load(std::memory_order_relaxed), &walkhelmet::kThroatDarkAt); lid.count) {
        g_origDrawIndexed[which](ctx, std::min<UINT>(lid.count, walkhelmet::kThroat), 0, lid.own ? 0 : base);
        static std::atomic<bool> s_said{false};
        if (!s_said.exchange(true))
            Log("Her collar: her throat closed in the game's own scenes with the pilot's arms (%d triangles, as black as its rim)", walkhelmet::kThroat / 3);
    }
    return true;
}
