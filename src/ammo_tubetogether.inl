// A tube shotgun's shells by hand on a server (issue #38; included into ammo.cpp's unnamed namespace before UpdateTube): the tube counted from
// the server mod's word (togethertube.h) instead of the game's firing state, which together mode doesn't read (#49). The hands' shell loading
// (hands.cpp: TubeLive, TubeDrawn, TubeCanTake, TubeLoadShell) works on it as in the campaign; a shell pushed home is told to the server
// (posebridge::NoteShell), which loads it. The chamber, the bolt and the pump are the game's there: nothing worked by hand writes them.

// Stands for the tube's firing state on a server (none is read there): never an address, only "the together tube is live".
constexpr uintptr_t kTogetherTube = 1;

std::mutex g_togetherTubeLock;  // (the count: the game's thread looks, the render thread's hand loads)
togethertube::Count g_togetherTube;
togethertube::Told g_togetherTold;
bool g_togetherTubePump = false;

bool TogetherTubeOn() {
    return !togetherpolicy::On(togetherpolicy::Feature::kAmmoByHand);
}

// The tube as the count has it now, published to the hands (PublishTube's atomics); the spare ones less the pending are the belly's.
void TogetherTubePublish() {
    Tube& t = g_tube;
    t.state = togethertube::StateOf(g_togetherTube, g_togetherTold, g_togetherTubePump);
    t.capacity = togethertube::TubeCapacity(g_togetherTold);
    PublishTube(-1, 0);
    const int spare = togethertube::Spare(g_togetherTube, g_togetherTold);
    g_tubeSpare.store(spare, std::memory_order_relaxed);
    g_tubeBelly.store(spare, std::memory_order_relaxed);
}

// Each look on a server: live while a tube shotgun is drawn in the hands with its shells by hand and the server has told its count.
void TogetherTubeStep() {
    const shellload::Gun* gun = skin::HeldTubeGun();
    togethertube::Told told;
    told.known = gun && skin::TubeByHand() && posebridge::ServerAmmoTold(told.loaded, told.spare, told.capacity) && told.capacity > 1;
    std::lock_guard<std::mutex> hold(g_togetherTubeLock);
    if (!told.known) {
        if (g_tube.firing == kTogetherTube) {
            Log("Shotgun: no longer drawn on a server: its shells by hand no longer counted");
            g_togetherTube = togethertube::Count{};
            g_togetherTold = togethertube::Told{};
            ForgetTube();
        }
        return;
    }
    const bool met = g_tube.firing != kTogetherTube;
    if (met) {
        ForgetTube();
        g_tube.firing = kTogetherTube;
        g_togetherTubePump = skin::HeldTubePump();
    }
    togethertube::See(g_togetherTube, told, GetTickCount64());
    g_togetherTold = told;
    TogetherTubePublish();
    if (met) {
        char words[160];
        Log("Shotgun: drawn on a server, its shells by hand counted from the server's word: %s, %d of %d in the tube, %d spare",
            TubeWords(g_tube.state, words, sizeof(words)), g_tube.state.tube, g_tube.capacity, told.spare);
    }
}

// A shell pushed home by hand on a server (into the tube, or laid in the open port): told to the server, counted pending till its count shows it.
shotgunammo::Load TogetherTubeShell(const char* where) {
    std::lock_guard<std::mutex> hold(g_togetherTubeLock);
    const shotgunammo::Load load = togethertube::Shell(g_togetherTube, g_togetherTold, GetTickCount64());
    if (load == shotgunammo::Load::kIn) {
        posebridge::NoteShell();
        TogetherTubePublish();
        Log("Shotgun: a shell pushed home %s by hand on a server: told to the server (%d in the gun with it, %d spare)", where,
            togethertube::Loaded(g_togetherTube, g_togetherTold), togethertube::Spare(g_togetherTube, g_togetherTold));
    } else {
        Log("Shotgun: a shell pushed home %s by hand on a server not counted: %s", where,
            load == shotgunammo::Load::kFull ? "the gun is full" : "no shell left to load");
    }
    return load;
}

// The bolt, the pump and the trigger on a server: the game's own (it fires and works the action, the server counts): said once a gun.
void TogetherTubeActionTheGames(const char* what) {
    static uintptr_t s_said = 0;
    static ULONGLONG s_saidAt = 0;
    const ULONGLONG now = GetTickCount64();
    if (s_said == kTogetherTube && now - s_saidAt < 30000)
        return;
    s_said = kTogetherTube;
    s_saidAt = now;
    Log("Shotgun: %s on a server: the game's own action (its chamber and the server's count as they are)", what);
}
