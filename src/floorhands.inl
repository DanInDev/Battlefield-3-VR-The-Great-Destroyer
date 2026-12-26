// hands.cpp's side of two rifle holsters (twoholsters.h) and of guns taken off the floor for real (floorgrab.h): included once, inside hands.cpp's own
// unnamed namespace, right before HostLyingAtChange. Nothing here runs with both words off but a flag's read.

void HolsterGun(int slot, char* out, size_t size);  // (below, with holsters' own)
twoholsters::Owned g_mine;  // the guns on the floor that are still in the game's slots, each drawn by the mod where it lies (g_hostList)
const char* HostedName(int looseId) {
    const int i = hostrules::Find(g_hostList, looseId);
    return i >= 0 ? g_hostList.h[i].name : "gun";
}
bool IsMine(int looseId) { return twoholsters::FindBody(g_mine, looseId) >= 0; }
const twoholsters::Mine* MineOf(int looseId) {
    const int i = twoholsters::FindBody(g_mine, looseId);
    return i >= 0 ? &g_mine.m[i] : nullptr;
}
uint32_t SlotWeaponId(int slot) {
    if (slot < 0 || slot >= holster::kSlots)
        return 0;
    holster::SlotIn slots[holster::kSlots];
    HolsterSlots(slots);
    return slots[slot].carried ? slots[slot].id : 0;
}
// The gun that lies now, as a record of it: its body, its slot and that slot's weapon, the slot still holding a gun of its kind. False: it isn't one.
bool MineNow(twoholsters::Mine& m) {
    m.looseId = g_gunLoose.id, m.slot = g_gunLoose.slot, m.kind = g_gunLoose.kind;
    m.id = SlotWeaponId(m.slot);
    return twoholsters::On() && g_gunLoose.id && !g_pick.lyingRetired && m.id && m.kind && holster::KeyOf(m.slot) != 0 &&
           ProfileIdOfRow(ammo::RowInSlot(m.slot)) == m.kind && twoholsters::FindSlot(g_mine, m.slot) < 0;
}
// "twoholsters": the lying gun stays where it lies though the game puts it back into its slot for another (HostLyingAtChange, before the game's draws of
// it stop). otherSlot: the slot the other goes into, if it's known: the lying gun's own means it goes into that pickup instead. arrived: the other is in a
// hand by now, this frame (g_gunLoose is the one that lay still).
bool HostLyingAtChange(bool taken, const char* why);
void KeepMineLying(const char* why, int otherSlot = -1, bool arrived = false) {
    twoholsters::Mine m;
    if (twoholsters::On() && (arrived || g_grasp.holder == grasp::Holder::kLoose) && g_gunLoose.slot != otherSlot && !HostedId(g_gunLoose.id) && MineNow(m))
        HostLyingAtChange(false, why);
}
void ForgetMine(int looseId) { twoholsters::Drop(g_mine, twoholsters::FindBody(g_mine, looseId)); }

// Each frame, before the candidates: a record whose gun left its slot or is drawn by the game again is over, its body off the ground.
void MineStep(uint32_t drawnKind, bool newLife) {
    static unsigned long long s_pressedFor = 0;
    if (g_pick.landedSide >= 0 && !g_pick.byUse && !newLife &&
        twoholsters::PressAgain(g_pick.landedAt, s_pressedFor, ammo::GameSlot(), g_pick.landedSlot, !g_scripted.load(std::memory_order_relaxed), GetTickCount64())) {
        const bool sent = input::SelectSlot(g_pick.landedSlot);
        Log("Free hands: the game's slot is %d still, %.1f s after the %s was taken off the ground: key %d %s", ammo::GameSlot(),
            static_cast<double>(GetTickCount64() - g_pick.landedAt) / 1000.0, pickups::Nice(g_pick.name), holster::KeyOf(g_pick.landedSlot),
            sent ? "pressed once more" : "couldn't be sent again");
    }
    if (!g_mine.n)
        return;
    if (newLife || !twoholsters::On()) {
        for (int i = g_mine.n - 1; i >= 0; --i) {
            const int id = g_mine.m[i].looseId;
            twoholsters::Drop(g_mine, i);
            EndHosted(id, newLife ? "a new life" : "twoholsters 0: it's in its slot, the D-pad or Y brings it");
        }
        return;
    }
    const int current = ammo::GameSlot();
    const ULONGLONG now = GetTickCount64();
    holster::SlotIn slots[holster::kSlots];
    HolsterSlots(slots);
    for (int i = g_mine.n - 1; i >= 0; --i) {
        twoholsters::Mine& mine = g_mine.m[i];
        if (g_pick.request && g_pick.request == g_pick.givesFor && g_pick.givesSlot == mine.slot)
            continue;  // (given up for the gun asked for: its slot may have that one a moment before the take is told; GiveUp has it then)
        const holster::SlotIn& s = slots[mine.slot];
        const twoholsters::SlotNow slotNow{s.carried ? s.id : 0, ProfileIdOfRow(ammo::RowInSlot(mine.slot)), ((g_holsterTaken >> mine.slot) & 1u) != 0};
        const twoholsters::End end = twoholsters::EndOf(mine, slotNow, drawnKind, current, now);
        const bool lies = twoholsters::LiesAgain(mine, now);
        const twoholsters::Mine m = mine;
        if (end == twoholsters::End::kNone && lies)
            Log("Free hands: the %s never came up (the game's slot is %d, its own %d): it lies where it was, a hand takes it up again", HostedName(m.looseId), current,
                m.slot);
        if (end == twoholsters::End::kNone || (end == twoholsters::End::kDrawn && m.looseId == g_gunLoose.id))
            continue;  // (it lies as the game's own drawn gun still: the switch to the other hasn't come)
        twoholsters::Drop(g_mine, i);
        EndHosted(m.looseId, end == twoholsters::End::kGone ? "its slot has another gun now, or none: it's in the pickup that one lay in, or the scene's"
                                                            : "it's the gun in the hands");
    }
}

// The body of one of them isn't drawn while the gun itself is shown in the hand that took it up (a take that comes to nothing shows it lying again) ...
bool ShownInHand(uint32_t kind);
bool NowLies(int looseId);  // (holsternow.inl)
bool MineInHand(int looseId) {
    const twoholsters::Mine* m = MineOf(looseId);
    return m && m->takenAt && ShownInHand(m->kind);
}
// ... and is drawn beside another gun of its very kind that the game draws from another slot.
bool MineBeside(int looseId) {
    const twoholsters::Mine* m = MineOf(looseId);
    const int current = ammo::GameSlot();
    return m && looseId != g_gunLoose.id && current >= 0 && current != m->slot && ProfileIdOfRow(ammo::RowInSlot(current)) == m->kind;
}
// Once a second, before the kept draws' sweep: kinds kept long while either word is on, but for one sweep as another level's kit is in.
void KeepKindsLong() {
    static bool s_other = false;
    const bool other = g_holster.memoForgot;
    gunhost::SetLong((twoholsters::On() || floorgrab::On() || holsternow::On()) && !(other && !s_other));
    s_other = other;
}

// ---- The guns the hands have had, by kind: where each hand grips them (a taken gun's hold before its own profile is known) ----
struct GripOf {
    uint32_t id = 0;
    float anchor[2][3] = {};
};
GripOf g_grips[24];
int g_gripsNext = 0;
const GripOf* GripFor(uint32_t id) {
    for (const GripOf& g : g_grips)
        if (id && g.id == id)
            return &g;
    return nullptr;
}
void NoteGrip(const gunprofile::Profile& p) {
    static uint32_t s_last = 0;
    if (!p.id || p.id == s_last || p.pose == gunprofile::Pose::kNone)
        return;
    s_last = p.id;
    GripOf* at = nullptr;
    for (GripOf& g : g_grips)
        if (g.id == p.id)
            at = &g;
    if (!at)
        at = &g_grips[g_gripsNext], g_gripsNext = (g_gripsNext + 1) % static_cast<int>(std::size(g_grips));
    at->id = p.id;
    std::memcpy(at->anchor, p.anchor, sizeof(at->anchor));
}

// ---- A gun taken, shown in the hand till the game draws it there (floorgrab.h) ----
struct Grab {
    bool on = false;
    int side = -1;
    uint32_t kind = 0;
    floorgrab::Show show = floorgrab::Show::kNothing;
    float from[12] = {};      // where it lay, in the room as it was taken
    float room[12] = {};      // where it is now, in the room ...
    bool have = false;
    uint32_t pickup = 0;      // its pickup, kept for its body (kFloor)
    bool hides = false;       // a swap's, shown by its kept draws: its body off the floor is out of sight meanwhile ...
    bool hidden = false;      // ... from their first picture in the hand
    ULONGLONG at = 0;
    int frames = 0;
};
Grab g_grab;
bool GivenWaits(uint32_t pickup);  // (a gun given up goes into that pickup: below)
bool ShownInHand(uint32_t kind) { return g_grab.on && g_grab.have && g_grab.show == floorgrab::Show::kKept && g_grab.kind == kind; }
// landed false: the take came to nothing, its gun lies where it lay.
void EndGrab(const char* how, bool landed = true) {
    if (!g_grab.on)
        return;
    const double ms = static_cast<double>(GetTickCount64() - g_grab.at);
    if (g_grab.show != floorgrab::Show::kNothing)
        Log("Free hands: the gun taken was shown in the %s hand %.2f s (%s, %d frames%s): %s", g_grab.side == 0 ? "left" : "right", ms / 1000.0,
            g_grab.show == floorgrab::Show::kKept ? "by its own draws as the mod kept them" : "by its body off the floor", g_grab.frames,
            g_grab.show == floorgrab::Show::kFloor && !floorcarry::Moved() ? ", its body never drawn: not shown" : "", how);
    else
        Log("Free hands: the gun taken came to the %s hand %.2f s after the squeeze (nothing of it kept to show before): %s",
            g_grab.side == 0 ? "left" : "right", ms / 1000.0, how);
    if (g_grab.show == floorgrab::Show::kFloor || g_grab.hides)
        floorcarry::End(landed);
    if (g_grab.show == floorgrab::Show::kFloor && !GivenWaits(g_grab.pickup))
        pickups::FinishTake(g_grab.pickup);
    skin::SetGrabbed(0, nullptr);
    g_grab = Grab{};
}
void StartGrab(int side, const pickups::Reach& c, const float* room, uint32_t kind, bool bodyKept, bool swap = false) {
    EndGrab("another was taken");
    if (!floorgrab::On() || (side != 0 && side != 1) || !Finite(room, 12))
        return;
    g_grab.on = true;
    g_grab.side = side;
    g_grab.kind = kind;
    g_grab.at = GetTickCount64();
    g_grab.show = floorgrab::ShowOf(floorgrab::Level(), kind && gunhost::Ready(kind, g_grab.at), bodyKept, floorcarry::Ready());
    std::memcpy(g_grab.from, room, sizeof(g_grab.from));
    g_grab.pickup = c.entity;
    g_grab.hides = swap && g_grab.show == floorgrab::Show::kKept;
    if (g_grab.show == floorgrab::Show::kFloor || g_grab.hides)
        floorcarry::Begin(c.blueprint, c.drawn);
}
// Each frame, before the arrival is asked for: the shown gun on its way to that hand's hold, and where a gun coming now starts from.
void GrabStep(const gunprofile::Profile& p, const float* fromHead, bool enabled) {
    floorcarry::OnFrame(floorgrab::Level() >= 2, pickups::Hooked());
    if (!g_grab.on)
        return;
    const ULONGLONG now = GetTickCount64();
    if (!enabled || now - g_grab.at > floorgrab::kMostShownMs + 500) {
        EndGrab(enabled ? "it never came" : "free hands asleep");
        return;
    }
    if (!g_pick.request && g_pick.landedSide < 0) {
        EndGrab(g_pick.refusedNow ? "the take came to nothing" : "it's the game's own now", !g_pick.refusedNow);
        return;
    }
    if (g_grab.hides && !g_grab.hidden && skin::GrabbedDrawn())
        floorcarry::PutUnder(), g_grab.hidden = true;
    const int s = g_grab.side;
    XrPosef seen{};
    // (As far up as its hand's glove is drawn: the floor he's on has a real hand under it drawn on top, solid.h's StepFloor, and the gun it takes goes with it.)
    const float up = solidrun::Lift(1 + s);
    // (Drawn though the game draws one of its kind, as long as that's another: the taken one's slot isn't the game's yet.)
    const auto showKept = [&] {
        float view[12];
        Compose(fromHead, g_grab.room, view);
        for (int i = 0; i < 3; ++i)
            view[i * 4 + 3] += fromHead[i * 4 + 1] * up;
        skin::SetGrabbed(g_grab.kind, view, p.id == g_grab.kind && !(g_pick.landedSide >= 0 && g_pick.landedSlot >= 0 && ammo::GameSlot() == g_pick.landedSlot));
    };
    if (!g_haveHandGun[s] || !HandPoseOf(s, seen)) {  // (out of sight: where it was in the room, whatever the head does)
        if (g_grab.have && g_grab.show == floorgrab::Show::kKept)
            showKept();
        return;
    }
    float headPose[12], hold[12], to[12];
    InvertRigid(fromHead, headPose);
    Compose(headPose, g_handGun[s], hold);
    const GripOf* taken = p.id == g_grab.kind ? nullptr : GripFor(g_grab.kind);
    if (!floorgrab::HoldFor(hold, taken ? taken->anchor[s] : p.anchor[s], p.anchor[s], to) ||
        !floorgrab::Lift(g_grab.from, to, static_cast<float>(now - g_grab.at) / 1000.0f, g_grab.room))
        return;
    g_grab.have = true;
    if (g_grab.show == floorgrab::Show::kNothing)
        return;
    ++g_grab.frames;
    float arms[12], world[12];
    if (g_haveLooseFrame) {
        Compose(g_looseFrame.roomToArms, g_grab.room, arms);
        std::memcpy(world, arms, sizeof(world));
        for (int i = 0; i < 3; ++i)
            world[i * 4 + 3] += static_cast<float>(g_looseFrame.origin[i]);
        world[7] += up;
        if (g_pick.landedSide >= 0 && Finite(world, 12))
            std::memcpy(g_pick.landedWorld, world, sizeof(g_pick.landedWorld));  // (the game's first picture of it, before it's in the hand)
        if (g_grab.show == floorgrab::Show::kFloor)
            floorcarry::Move(world);
    }
    if (g_grab.show == floorgrab::Show::kKept)
        showKept();
}
// A gun arriving starts from where it's shown.
void GrabArrives(float* from) {
    if (g_grab.on && g_grab.have && g_grab.show != floorgrab::Show::kNothing)
        std::memcpy(from, g_grab.room, sizeof(g_grab.room));
}

// ---- A gun given up for another off the floor (floorswap.h): it lies where it was let go of, drawn by the mod, till the game's own pickup of it is there ----
struct GivenUp {
    bool on = false;
    uint32_t swap = 0, pickup = 0, blueprint = 0;  // its swap (pickups::SwapSettled), the pickup it goes into, its blueprint
    int looseId = 0;                               // its lying copy (0: none any more)
    uint32_t kind = 0;
    char name[48] = "";
    bool have = false, rests = false;              // where the copy lies (the world, rows: rotation | translation), at rest there
    float world[12] = {};
    int settled = 0;
    bool watched = false;                          // the draws of its own body there are counted (floorcarry::Watch)
    floorswap::State state;
};
GivenUp g_given;  // one at a time (pickups.cpp puts an earlier one in its pickup before it serves another take)
bool GivenWaits(uint32_t pickup) { return g_given.on && g_given.pickup == pickup; }
bool IsGiven(int looseId) { return g_given.on && looseId && g_given.looseId == looseId; }
// Drawn whatever the game draws, once it's no more the game's own gun lying: one of its kind drawn then is another.
bool GivenBeside(int looseId) { return IsGiven(looseId) && looseId != g_gunLoose.id; }
void ForgetGiven(int looseId) {
    if (IsGiven(looseId))
        g_given.looseId = 0;
}
// Its copy off the ground, unless it's the game's own gun lying still (then only the mod's own draws of it end); and its record over.
void BareGiven(const char* why) {
    const int id = g_given.looseId;
    g_given.looseId = 0;
    if (id && id == g_gunLoose.id)
        hostrules::Drop(g_hostList, id);
    else if (id)
        EndHosted(id, why);
}
void EndGiven(const char* why) {
    if (!g_given.on)
        return;
    BareGiven(why);
    g_given = GivenUp{};
    floorcarry::Watch(0, nullptr, 0.0f);
    floorcarry::Done();
}
// The mod's own draws of it as soon as they're kept (never the M416's nor the SMAW's: drawn another way), so it lies on as the game stops drawing it.
void HostGiven() {
    if (!g_given.looseId || g_given.looseId != g_gunLoose.id || HostedId(g_given.looseId) || !g_gunLoose.have || !loose::Has(g_given.looseId) || !skin::LyingHostOn() ||
        !g_given.kind || !gunhost::Ready(g_given.kind, GetTickCount64()))
        return;
    hostrules::Hosted h;
    h.looseId = g_gunLoose.id;
    h.kind = g_given.kind;
    h.keep = true;  // (not while the game draws it itself: its own lying gun still)
    h.name = g_gunLoose.name;
    h.sound = static_cast<int>(g_gunLoose.sound);
    std::memcpy(h.bone, g_gunLoose.bone, sizeof(h.bone));
    std::memcpy(h.origin, g_gunLoose.origin, sizeof(h.origin));
    h.have = true;
    h.since = GetTickCount64();
    if (hostrules::Add(g_hostList, h))
        Log("Host: the %s given up lies on where it was let go of, drawn by the mod (loose #%d) till the game's own pickup of it is drawn there", h.name, h.looseId);
}
// A take landed whose slot's gun lies on the ground and stays there (Swap::stays): that gun's record. retired: it's the one the game still draws lying.
void GiveUp(const pickups::Swap& swap, bool retired) {
    int k = 0;
    while (k < swap.changed && k < pickups::kMostSlots && !swap.wentBlueprint[k])
        ++k;
    if (k >= swap.changed || k >= pickups::kMostSlots)
        return;
    EndGiven("another gun is given up");
    g_given.on = true;
    g_given.swap = swap.serial, g_given.pickup = swap.entity, g_given.blueprint = swap.wentBlueprint[k];
    g_given.state.at = GetTickCount64();
    strncpy_s(g_given.name, pickups::Nice(swap.went[k]), _TRUNCATE);
    const int mine = twoholsters::FindSlot(g_mine, swap.slot[k]);
    if (retired)
        g_given.looseId = g_gunLoose.id, g_given.kind = g_gunLoose.kind;
    else if (mine >= 0)
        g_given.looseId = g_mine.m[mine].looseId, g_given.kind = g_mine.m[mine].kind;
    twoholsters::Drop(g_mine, mine);  // (his own in that slot no more: its body, if it's hosted, is this record's now)
    HostGiven();
}
// After loose's Step: where its copy lies now.
void SeeGiven(const loose::Result& r, const loose::Frame& f) {
    if (!g_given.on || !g_given.looseId)
        return;
    for (int k = 0; k < r.poses; ++k) {
        const loose::Pose& p = r.pose[k];
        if (p.id != g_given.looseId || !Finite(p.bone, 12))
            continue;
        std::memcpy(g_given.world, p.bone, sizeof(g_given.world));
        for (int i = 0; i < 3; ++i)
            g_given.world[i * 4 + 3] += static_cast<float>(f.origin[i]);
        g_given.have = true, g_given.rests = p.resting;
        return;
    }
}
// Each frame, after the shown gun's: where it lies told to the game's side, its pickup given to it once the hand has done with the taken one's body, and
// the copy off the ground once the game draws its own there.
void GivenStep(bool newLife) {
    if (!g_given.on)
        return;
    if (newLife) {
        EndGiven("a new life");
        return;
    }
    HostGiven();
    if (!g_given.settled) {
        if (g_given.have)
            pickups::LiesAt(g_given.pickup, g_given.world, g_given.rests);
        floorcarry::Wait();
        g_given.settled = pickups::SwapSettled(g_given.swap);
    }
    if (g_given.settled == 1 && g_given.have) {  // (its pickup may have it before where the copy lies is first seen here)
        if (g_given.watched)
            floorcarry::Lies(g_given.world);
        else
            floorcarry::Watch(g_given.blueprint, g_given.world, g_given.rests ? floorswap::kNearRest : floorswap::kNearFalling);
        g_given.watched = true;
    }
    floorswap::Now n;
    n.now = GetTickCount64();
    n.shown = g_grab.on && g_grab.pickup == g_given.pickup;
    n.copy = g_given.looseId && loose::Has(g_given.looseId);
    n.rests = g_given.rests;
    n.games = g_given.looseId && g_given.looseId == g_gunLoose.id;
    n.settled = g_given.settled;
    n.counted = floorcarry::Ready();
    n.drawn = floorcarry::Watched();
    const floorswap::Next next = floorswap::Step(g_given.state, n);
    if (next.ask)
        pickups::FinishTake(g_given.pickup);
    if (next.over)
        EndGiven(next.why);
    else if (next.bare)
        BareGiven(next.why);
}
// Where that slot's gun lies on the ground (the world, rows: rotation | translation), and at rest there; false: it lies nowhere the mod knows of.
bool LiesOf(int slot, float* world, bool& rests) {
    const float* bone = nullptr;
    const int* origin = nullptr;
    if (g_gunLoose.id && g_gunLoose.have && g_gunLoose.slot == slot && !g_pick.lyingRetired) {
        bone = g_gunLoose.bone, origin = g_gunLoose.origin, rests = g_gunLoose.resting;
    } else if (const int m = twoholsters::FindSlot(g_mine, slot); m >= 0) {
        if (const int i = hostrules::Find(g_hostList, g_mine.m[m].looseId); i >= 0 && g_hostList.h[i].have)
            bone = g_hostList.h[i].bone, origin = g_hostList.h[i].origin, rests = true;  // (there since before the gun he had after it)
    }
    if (!bone)
        return false;
    std::memcpy(world, bone, 12 * sizeof(float));
    for (int i = 0; i < 3; ++i)
        world[i * 4 + 3] += static_cast<float>(origin[i]);
    return Finite(world, 12);
}

// ---- The takes ----
// The player's own guns on the floor among what a hand may take: after the game's (n of them), no pickup of theirs (entity 0). How many in all.
int AddMine(int n, const float* armsToRoom) {
    for (int k = 0; k < g_mine.n && n < grasp::kMostCandidates; ++k) {
        const twoholsters::Mine& m = g_mine.m[k];
        if (m.takenAt)
            continue;  // (on its way into a hand)
        const int i = hostrules::Find(g_hostList, m.looseId);
        const recoilguns::Row* row = recoilguns::ByBody(m.kind);
        const gunbodies::Body* body = row ? gunbodies::For(row->shape) : nullptr;
        if (i < 0 || !g_hostList.h[i].have || !body || m.looseId == g_gunLoose.id)
            continue;
        const hostrules::Hosted& h = g_hostList.h[i];
        pickups::Reach& r = g_reach[n];
        r = pickups::Reach{};
        r.slot = m.slot;
        strncpy_s(r.name, h.name, _TRUNCATE);
        std::memcpy(r.drawn, h.bone, sizeof(r.drawn));
        for (int a = 0; a < 3; ++a)
            r.drawn[a * 4 + 3] += static_cast<float>(h.origin[a]), r.boxMin[a] = body->hullMin[a], r.boxMax[a] = body->hullMax[a];
        r.boxLearned = true;
        ++n;
    }
    return n;
}
// The gun taken is one of the player's own, on the floor since he let go of it, in its slot all the while: its slot's key, the gun shown in the hand, its
// arrival due as a take's. False: a pickup of the game's.
bool TakeMine(int side, int candidate, float reach) {
    if (side < 0 || candidate < 0 || candidate >= g_reachCount || g_reach[candidate].entity)
        return false;
    const pickups::Reach c = g_reach[candidate];
    const int at = twoholsters::FindSlot(g_mine, c.slot);
    const uint32_t kind = at >= 0 ? g_mine.m[at].kind : 0;
    KeepMineLying("another gun of yours was taken up", c.slot);
    if (at < 0 || !input::SelectSlot(c.slot)) {
        Log("Free hands: the %s hand reaches for the %s on the ground (slot %d): not taken (%s)", side == 0 ? "left" : "right", c.name, c.slot,
            at < 0 ? "it's gone" : "its key couldn't be sent");
        g_pick.refusedNow = true;
        return true;
    }
    Log("Free hands: the %s hand took the %s off the ground (%.0f cm from it; slot %d, key %d)", side == 0 ? "left" : "right", c.name, reach * 100.0f, c.slot,
        holster::KeyOf(c.slot));
    g_pick.request = 0;
    g_pick.side = g_pick.landedSide = side;
    g_pick.landedId = kind;
    g_pick.landedAny = g_pick.freed = g_pick.byUse = g_pick.giveBack = g_pick.magnet = false;
    g_pick.sameKind = false;  // (never the gun drawn now, though of its kind: twoholsters::SwitchAwaited)
    g_pick.wasId = g_profileWas;
    g_pick.landedSlot = c.slot;
    g_pick.landedAt = GetTickCount64(), g_pick.landedFrames = 0;
    g_pickTookAt = g_pick.landedAt;
    strncpy_s(g_pick.name, c.name, _TRUNCATE);
    std::memcpy(g_pick.landedWorld, c.drawn, sizeof(g_pick.landedWorld));
    const float middle[3] = {(c.boxMin[0] + c.boxMax[0]) / 2, (c.boxMin[1] + c.boxMax[1]) / 2, (c.boxMin[2] + c.boxMax[2]) / 2};
    Transform(c.drawn, middle, g_pick.centreWorld);
    StartGrab(side, c, g_reachRoom[candidate].room, kind, false);
    g_mine.m[at].takenAt = g_pick.landedAt;  // (its body goes as the game draws it: MineStep)
    return true;
}
// Each frame, each hand: the tick as it comes to a gun on the floor (floorgrab.h).
void FloorTick(int side, bool near1, bool holds, unsigned long long now) {
    static floorgrab::TickState s_tick[2];
    if (floorgrab::Tick(s_tick[side], near1, holds, now))
        input::Buzz(side, floorgrab::kTickAmp, floorgrab::kTickSeconds);
}
// Where a take of that pickup would put its gun (twoholsters.h), the soldier's slots as now.
twoholsters::PlanOut PlanOf(const pickups::Reach& c, const holster::SlotIn* slots, twoholsters::PlanIn& in) {
    in.on = twoholsters::On();
    in.entries = c.entries, in.entriesAll = c.entriesAll;
    for (int e = 0; e < c.entries && e < twoholsters::kMostEntries; ++e)
        in.entry[e].gun = c.entryGun[e], in.entry[e].slot = c.entrySlot[e], in.entry[e].alt = c.entryAlt[e], in.entry[e].linked = c.entryLinked[e];
    in.plain = c.kind == pickups::kDrop && !c.replaceAll && !c.unspawnOrStatic;
    in.placed = c.kind == pickups::kPlaced && !c.replaceAll && !c.unspawnOrStatic;
    const recoilguns::Row* row = recoilguns::ByName(c.name);
    in.launcher = row && recoil::Launcher(row->kind);
    for (int k = 0; k < holster::kSlots; ++k) {
        if (slots[k].carried)
            in.carried |= 1u << k;
        if (holster::HolsteredAt(g_holsterSet, slots, g_holster, k, HolsterHolder(g_grasp.holder)) != holster::Place::kNone)
            in.shoulder |= 1u << k;
    }
    in.current = ammo::GameSlot();
    return twoholsters::Plan(in);
}
// X held's own take (the game's R) of a soldier's drop would put a shoulder's gun into it: words, and felt, once a press (input.cpp's HolsteredSwap).
bool GameTakesOffShoulder(const char* name, int entries, int entriesAll, const int* slot, const int* alt, const int* linked, const bool* gun, bool notPlain,
                          pickups::Kind kind, char* words, size_t size) {
    if (!twoholsters::On())
        return false;
    pickups::Reach c;
    c.entries = entries, c.entriesAll = entriesAll, c.unspawnOrStatic = notPlain, c.kind = kind;
    for (int e = 0; e < entries && e < pickups::kMostContent; ++e)
        c.entrySlot[e] = slot[e], c.entryAlt[e] = alt[e], c.entryLinked[e] = linked[e], c.entryGun[e] = gun[e];
    holster::SlotIn slots[holster::kSlots];
    HolsterSlots(slots);
    twoholsters::PlanIn in;
    PlanOf(c, slots, in);
    const int off = twoholsters::TakesOffShoulder(in);
    if (off < 0)
        return false;
    if (words && size) {
        char has[48];
        HolsterGun(off, has, sizeof(has));
        snprintf(words, size, "two holsters: the game would take %s (slot %d) off its holster for the %s: take that one off the floor by hand", has, off, name);
    }
    for (int s = 0; s < 2; ++s) {
        const holster::Pulse pulse = holster::RefusePulse(g_holsterSet, g_holster, s);
        if (pulse.seconds > 0.0f)
            input::Buzz(s, pulse.amplitude, pulse.seconds);
    }
    return true;
}
// The take could only go where a gun at a holster is, and would empty that one by itself (twoholsters.h's kShoulder). Not taken, said
// and felt as holsters' own refusal: he frees one by taking its gun out and dropping it.
bool TakeFull(int side, int candidate, float reach) {
    if (!twoholsters::On() || side < 0 || candidate < 0 || candidate >= g_reachCount || !g_reach[candidate].entity || !g_holsterSet.on)
        return false;
    const pickups::Reach& c = g_reach[candidate];
    holster::SlotIn slots[holster::kSlots];
    HolsterSlots(slots);
    twoholsters::PlanIn in;
    const twoholsters::PlanOut plan = PlanOf(c, slots, in);
    if (plan.how != twoholsters::How::kShoulder)
        return false;
    Log("Holster: two holsters: the %s hand reaches for the %s (%.0f cm from it): not taken: %s: take one out and drop it first", side == 0 ? "left" : "right",
        pickups::Nice(c.name), reach * 100.0f, plan.why);
    const holster::Pulse pulse = holster::RefusePulse(g_holsterSet, g_holster, side);
    if (pulse.seconds > 0.0f)
        input::Buzz(side, pulse.amplitude, pulse.seconds);
    g_pick.request = 0;
    g_pick.side = side;
    g_pick.magnet = g_pick.giveBack = false;
    strncpy_s(g_pick.name, c.name, _TRUNCATE);
    g_pick.refusedNow = true;
    return true;
}
// The plan of a take that is made, into this Update's candidate (its entries' slots: TakeCheck goes by them) and put (what RequestTake writes; its entries
// 0: nothing, the game's own way), said.
void PlanTake(pickups::Reach& c, pickups::Put& put) {
    if ((!twoholsters::On() && floorgrab::Level() < 2) || !c.entity || !g_holsterSet.on)
        return;
    holster::SlotIn slots[holster::kSlots];
    HolsterSlots(slots);
    twoholsters::PlanIn in;
    const twoholsters::PlanOut plan = PlanOf(c, slots, in);
    if (plan.gunSlot < 0 || plan.gunSlot >= holster::kSlots || c.entries > pickups::kMostContent)
        return;
    put.gunSlot = plan.gunSlot;  // (for TakeAsked too, with nothing written)
    bool empty = in.plain && c.entriesAll == c.entries, restEmpty = empty;
    for (int e = 0; e < c.entries; ++e) {
        const bool into = plan.slot[e] >= 0 && plan.slot[e] < holster::kSlots && !slots[plan.slot[e]].carried;
        empty = empty && into;
        restEmpty = restEmpty && (into || (c.entryGun[e] && plan.slot[e] == plan.gunSlot));
    }
    const uint32_t kind = ProfileIdFor(c.name);
    // A full place whose gun lies on the floor (floorswap.h): that one stays where it lies, and the taken one's body is kept for the hand as in an empty one.
    floorswap::AskIn ask;
    ask.ready = floorswap::On() && twoholsters::On() && pickups::SwapReady();
    ask.lying = plan.how == twoholsters::How::kLying;
    ask.drop = in.plain && c.entriesAll == c.entries;
    ask.restEmpty = restEmpty;
    ask.carry = floorgrab::Level() >= 2 && floorcarry::Ready();
    const floorswap::Ask swap = floorswap::Of(ask);
    put.swap = swap.swap;
    put.lies = put.swap && LiesOf(plan.gunSlot, put.at, put.rests);
    put.keep = swap.keep || (empty && floorgrab::Level() >= 2 && floorcarry::Ready() && !(kind && gunhost::Ready(kind, GetTickCount64())));
    if (twoholsters::On())
        for (int e = 0; e < c.entries; ++e)
            c.entrySlot[e] = plan.slot[e];
    if (plan.write || put.keep) {
        put.entries = c.entries;
        for (int e = 0; e < c.entries; ++e)
            put.slot[e] = plan.slot[e], put.gun[e] = c.entryGun[e];
        put.gunSlotWeapon = slots[plan.gunSlot].carried ? slots[plan.gunSlot].id : 0;
    }
    if (twoholsters::On())
        Log("Holster: two holsters: the %s goes into the game's slot %d (%s)", pickups::Nice(c.name), plan.gunSlot, plan.why);
}
// A take asked: the player's own gun on the floor stays there unless it gives its slot; the gun taken is shown in the hand.
void TakeAsked(int side, int candidate, const pickups::Put& put) {
    if (!g_pick.request || candidate < 0 || candidate >= g_reachCount)
        return;
    const pickups::Reach& c = g_reach[candidate];
    if (put.gunSlot >= 0)
        KeepMineLying("another gun was taken up", put.gunSlot);
    if (GivenWaits(c.entity))
        EndGiven("a hand takes it up again");
    g_pick.givesFor = put.swap ? g_pick.request : 0, g_pick.givesSlot = put.gunSlot;
    StartGrab(side, c, g_reachRoom[candidate].room, ProfileIdFor(c.name), put.keep, put.swap);
}
