// The knife let go of, thrown, caught (knifefree.h has the rules and says what it does; weapon.txt "knifefree 0/1", on without a line): in the game. Part of
// hands.cpp, after StepLoose's own things and before its hosting: KnifeFreeStep round knifehip's step (KnifeHipStep), KnifeFreeBefore and KnifeFreeHosted round
// loose's step, KnifeFreeHands once each frame's gloves are placed. The knife that flies or lies is drawn from its kept draws (holsternow.h's KeptKind) by
// skin.cpp's hosted list, at the pose here, the game's own left out as with any knife that's in no hand.

constexpr int kLooseKnife = 7;  // skin.cpp's LooseKind goes to 6: drawn by none of its copies

struct KnifeFree {
    knifefree::State st;
    int start = -1;               // the hand that let it go this frame: it starts in KnifeFreeBefore
    int id = 0;                   // its body in loose while it flies or lies
    bool have = false;            // its pose is known
    float pose[12] = {};          // in the arms' space ...
    int origin[3] = {};           // ... with that origin
    bool haveTip = false;
    float tip[3] = {};            // its tip the frame before (the world), and its speed
    float tipSpeed[3] = {};
    bool haveHeld = false;        // in a hand: where it was drawn last frame, the same way
    float held[12] = {};
    int heldOrigin[3] = {};
    bool haveGlove[2] = {};
    float glove[2][12] = {};      // each hand's own glove last frame, in the arms' space
    knifefree::Face face;
    uint32_t cast = 0;            // the way ahead, asked
    ULONGLONG castAt = 0;
    ULONGLONG landedAt = 0;
    bool haveWas = false;         // the frame before, in the world: what of it meets a man on the way (KnifeFreeMen)
    float was[12] = {};
    float from[3] = {};           // where it was let go of, in the world
    bool spent = false;           // it met a man on this flight: no other
    bool inMan = false;           // stuck in one: where his bones are (knifethrown.inl)
};
KnifeFree g_kf;
std::atomic<bool> g_knifeInNoHand{false};  // up, and in no hand: no trigger is the knife's (FireHand)

uint32_t KnifeKept() { return holsternow::KeptKind(holsternow::kKnife); }
// A pose of another origin's in this one's arms' space.
void KnifeRebase(const float* pose, const int* from, const int* to, float* out) {
    std::memcpy(out, pose, 12 * sizeof(float));
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += static_cast<float>(from[i] - to[i]);
}
void KnifeFreeGone() {
    if (g_kf.id)
        loose::Remove(g_kf.id);
    stabkillrun::ThrownOver();
    const knifefree::State st = g_kf.st;
    const bool held = g_kf.haveHeld;
    KnifeFree fresh;
    fresh.st = st;
    std::memcpy(fresh.held, g_kf.held, sizeof(fresh.held));
    std::memcpy(fresh.heldOrigin, g_kf.heldOrigin, sizeof(fresh.heldOrigin));
    fresh.haveHeld = held;
    std::memcpy(fresh.haveGlove, g_kf.haveGlove, sizeof(fresh.haveGlove));
    std::memcpy(fresh.glove, g_kf.glove, sizeof(fresh.glove));
    g_kf = fresh;
}

// weapon.txt "knifefreetest 1", nobody in the headset and the stand-in on: the hands scripted at the rib cage as "kniferibtest" has them, and what each let-go
// throws it with (m/s ahead and up, turns a second), so all of it is filmed with nobody there. The stand-in's gloves stay where they are.
struct KnifeFreeRound {
    int ms;
    int hand;
    bool rib;       // at the rib cage (else on the lap)
    float squeeze;
    float ahead, up, turns;  // of a let-go
    bool there;     // that hand taken as within reach of the knife
    const char* what;
    int at = 0;     // of a let-go: at the nearest man within 12 m, 1 its point first, -1 its handle first (not at ahead, up and turns)
};
constexpr KnifeFreeRound kKnifeFreeRounds[] = {
    {500, 1, true, 1.0f, 0, 0, 0, false, "the right hand draws it at the rib cage"},
    {1500, 1, false, 1.0f, 0, 0, 0, false, "out with it"},
    {3000, 1, false, 0.0f, 6.0f, 1.0f, 1.0f, false, "the right hand opens: thrown ahead at 6 m/s"},
    {9500, 1, true, 1.0f, 0, 0, 0, false, "back 5 s after: drawn again, the hand the other way round: blade up"},
    {10500, 1, false, 1.0f, 0, 0, 0, false, "out with it"},
    {12000, 1, false, 0.0f, 0.0f, 2.2f, 0.0f, false, "let go of upwards at 2.2 m/s"},
    {12400, 1, false, 1.0f, 0, 0, 0, true, "caught by the same hand"},
    {14000, 0, false, 1.0f, 0, 0, 0, true, "the left hand takes it out of the right, blade up"},
    {15000, 1, false, 0.0f, 0, 0, 0, false, "the right opens (nothing: it has none)"},
    {16500, 0, false, 0.0f, 0.3f, 0.0f, 0.0f, false, "the left hand drops it"},
    {18700, 1, true, 0.0f, 0, 0, 0, false, "a hand comes to the sheath: it's there"},
    {19400, 1, false, 0.0f, 0, 0, 0, false, "the hand away: the gun comes back"},
    {22000, -1, false, 0.0f, 0, 0, 0, false, "over"},
};
// "knifefreetest 2": at the nearest man, whoever he is (a friend: it must only knock), by its point, then by its handle, then by its point again.
constexpr KnifeFreeRound kKnifeFreeAtMen[] = {
    {500, 1, true, 1.0f, 0, 0, 0, false, "the right hand draws it at the rib cage"},
    {1500, 1, false, 1.0f, 0, 0, 0, false, "out with it"},
    {3000, 1, false, 0.0f, 9.0f, 0, 0, false, "thrown at the nearest man, its point first", 1},
    {9500, 1, true, 1.0f, 0, 0, 0, false, "drawn again"},
    {10500, 1, false, 1.0f, 0, 0, 0, false, "out with it"},
    {12000, 1, false, 0.0f, 9.0f, 0, 0, false, "thrown at the nearest man, its handle first", -1},
    {18500, 1, true, 1.0f, 0, 0, 0, false, "drawn again"},
    {19500, 1, false, 1.0f, 0, 0, 0, false, "out with it"},
    {21000, 1, false, 0.0f, 9.0f, 0, 0, false, "thrown at the nearest man, its point first", 1},
    {27500, -1, false, 0.0f, 0, 0, 0, false, "over"},
};
const KnifeFreeRound* g_knifeFreeStep = nullptr;  // the step it's at, null: not running
// The way to him from there at that speed (the drop reckoned in), and the knife turned to come at him so. False: nobody within 12 m.
bool KnifeFreeAtMan(const KnifeFreeRound& r, const loose::Frame& f, float* bone, float* v) {
    float from[3], at[3], d[3];
    for (int i = 0; i < 3; ++i)
        from[i] = bone[i * 4 + 3] + static_cast<float>(f.origin[i]);
    if (!stabkillrun::ThrownNearest(from, 12.0f, at))
        return false;
    for (int i = 0; i < 3; ++i)
        d[i] = at[i] - from[i];
    const float t = knifefree::Length(d) / r.ahead;
    for (int i = 0; i < 3; ++i)
        v[i] = d[i] / t;
    v[1] += 0.5f * 9.81f * t;
    float y[3] = {-v[0], -(v[1] - 9.81f * t), -v[2]}, up[3] = {0, 1, 0}, x[3], z[3];
    const float n = knifefree::Length(y) * static_cast<float>(r.at);
    for (float& c : y)
        c /= n;
    knifestab::Cross(up, y, x);
    if (!knifestab::Unit(x))
        return false;
    knifestab::Cross(x, y, z);
    for (int i = 0; i < 3; ++i)
        bone[i * 4] = x[i], bone[i * 4 + 1] = y[i], bone[i * 4 + 2] = z[i];
    return true;
}
bool KnifeFreeTest(knifehip::In& in, knifefree::Seen& s) {
    static int s_round = 0;
    static ULONGLONG s_start = 0;
    static int s_said = -1;
    const int asked = knifefree::g_test.load(std::memory_order_relaxed);
    if (asked != s_round)
        s_round = asked, s_start = 0, s_said = -1;
    g_knifeFreeStep = nullptr;
    if (s_round < 1 || !input::StandInOn())
        return false;
    if (!s_start)
        s_start = in.nowMs;
    const ULONGLONG t = in.nowMs - s_start;
    const KnifeFreeRound* const rounds = s_round == 2 ? kKnifeFreeAtMen : kKnifeFreeRounds;
    const int count = static_cast<int>(s_round == 2 ? std::size(kKnifeFreeAtMen) : std::size(kKnifeFreeRounds));
    int at = -1;
    float squeeze[2] = {};
    bool rib[2] = {}, there[2] = {};
    for (int i = 0; i < count && static_cast<ULONGLONG>(rounds[i].ms) <= t; ++i) {
        const KnifeFreeRound& r = rounds[i];
        at = i;
        if (r.hand < 0) {
            if (s_said < i)
                Log("Knife free test: over");
            s_said = i;
            return false;
        }
        squeeze[r.hand] = r.squeeze, rib[r.hand] = r.rib, there[r.hand] = r.there;
    }
    if (at > s_said) {
        s_said = at;
        Log("Knife free test: %.1f s: %s", static_cast<double>(rounds[at].ms) / 1000.0, rounds[at].what);
    }
    g_knifeFreeStep = at >= 0 ? &rounds[at] : nullptr;
    in.body = true;
    for (int h = 0; h < 2; ++h) {
        knifehip::Hand& k = in.hand[h];
        k.seen = holster::Seen::kSeen;
        const holster::Egg egg = knifehip::EggOf(g_holsterSet);
        for (int i = 0; i < 3; ++i)
            k.at[i] = rib[h] ? egg.mid[i] : i == 0 ? (h ? 0.15f : -0.15f) : i == 1 ? -0.62f : 0.28f;
        k.read = k.own = true;
        k.squeeze = squeeze[h];
        k.busy = k.holds = k.carries = k.grenade = k.floor = false;
        s.reach[h] = there[h] ? 0.05f : 1e9f;
        s.speed[h] = rib[h] ? 0.3f : 3.0f;
    }
    s.sheath[0] = s.sheath[1] = s_round == 1 && t >= 9000 ? -1.0f : 1.0f;  // (its hold said too, the stand-in's gloves being where they are: both are filmed)
    if (s_round == 1)
        s.along[0] = -1.0f;
    in.gunLies = in.take = false;
    return true;
}

// Round knifehip's step, each frame (KnifeHipStep). With the word off: that alone.
knifehip::Out KnifeFreeStep(knifehip::In& in, bool newLife, bool stowed) {
    using knifefree::Where;
    static const char* const kSide[2] = {"left", "right"};
    knifefree::Seen s;
    s.on = knifefree::On();
    knifefree::Mine mine;
    if (!s.on && g_kf.st.where == Where::kNone) {
        g_knifeInNoHand.store(false, std::memory_order_relaxed);
        knifeup::Hold(false);
        return knifefree::Step(g_kf.st, g_knifeHip, in, s, mine);
    }
    const ULONGLONG now = in.nowMs;
    stabkillrun::ThrownPending(now);
    s.newLife = newLife;
    s.ladder = ladder::Climbing();
    s.knife = in.kind[knifehip::kKnifeSlot] == slotkeys::Kind::kKnife;
    s.stowed = stowed;
    s.drawn = g_knifeInHand >= 0 && g_knifeInHand == g_knifeHip.hand;
    s.ready = skin::LooseOn() && skin::LyingHostOn() && (floorgrab::On() || twoholsters::On()) && g_hostList.n < hostrules::kMostHosted &&
              gunhost::Ready(KnifeKept(), now);
    // Where it is against each hand, as the last frame had them.
    const bool outThere = knifefree::Out(g_kf.st.where) && g_kf.have;
    const bool inHand = g_kf.st.where == Where::kNone && g_kf.haveHeld && s.drawn;
    if (g_haveLooseFrame) {
        float pose[12], ahead[12];
        const bool known = outThere || inHand;
        if (known)
            KnifeRebase(outThere ? g_kf.pose : g_kf.held, outThere ? g_kf.origin : g_kf.heldOrigin, g_looseFrame.origin, pose);
        std::memcpy(ahead, pose, known ? sizeof(ahead) : 0);
        if (known && g_kf.st.where == Where::kAir)
            for (int i = 0; i < 3; ++i)
                ahead[i * 4 + 3] += g_kf.tipSpeed[i] * 0.03f;  // (the picture it's seen in)
        for (int h = 0; h < 2; ++h) {
            XrPosef p{};
            float v[3], w[3];
            if (HandVelocityOf(h, v, w) && Finite(v, 3))
                s.speed[h] = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (known && HandPoseOf(h, p)) {
                const float room[3] = {p.position.x, p.position.y, p.position.z};
                float at[3];
                Transform(g_looseFrame.roomToArms, room, at);
                s.reach[h] = std::fmin(knifefree::Reach(pose, at), knifefree::Reach(ahead, at));
            }
            if (g_kf.haveGlove[h]) {
                float first[12], way[3], blade[3] = {0.0f, -1.0f, 0.0f};
                knifehand::Place(h, g_kf.glove[h], kniferows::kHold.rel, first);
                knifefree::Along(first, way);
                s.sheath[h] = knifefree::Dot(way, blade);
                if (known)
                    knifefree::Along(pose, blade), s.along[h] = knifefree::Dot(way, blade);
            }
        }
    }
    s.second = knifeup::kReady && !skin::KnifeHandLoose() && !skin::KnifeHandPath() && !skin::DimaArmsLately();  // (its own rest and fingers: drawn firm alone, the Marines' hands)
    const bool test = KnifeFreeTest(in, s);
    if (test)
        s.newLife = newLife;
    const Where was = g_kf.st.where;
    const knifehip::Out o = knifefree::Step(g_kf.st, g_knifeHip, in, s, mine);
    const char* hand = mine.hand == 0 || mine.hand == 1 ? kSide[mine.hand] : "?";
    const double after = static_cast<double>(mine.after) / 1000.0;
    switch (mine.event) {
    case knifefree::Event::kLetGo:
        g_kf.start = mine.hand;
        break;
    case knifefree::Event::kStays: {
        static ULONGLONG s_staysAt = 0;  // (a fight's grips open and close many times a second)
        static knifefree::Why s_staysWhy = knifefree::Why::kNone;
        if (mine.why != s_staysWhy || now - s_staysAt >= 2000)
            s_staysWhy = mine.why, s_staysAt = now,
            Log("Knife free: the %s hand opened and the knife stays in it: %s", hand, knifefree::WhyWord(mine.why));
        break;
    }
    case knifefree::Event::kSheathed:
        if (mine.why == knifefree::Why::kOver)
            Log("Knife free: the knife let go of before is in its sheath, not in the %s hand: %s", hand, knifefree::WhyWord(mine.why));
        else if (mine.from == Where::kNone)
            Log("Knife free: the %s hand let go of the knife at its sheath: it's back in it", hand);
        else
            Log("Knife free: the knife is back in its sheath %.1f s after it was let go of (it was %s): %s", after, knifefree::WhereWord(mine.from),
                knifefree::WhyWord(mine.why));
        break;
    case knifefree::Event::kBackAtOnce:
        Log("Knife free: the knife isn't out any more (it was %s): %s", knifefree::WhereWord(mine.from), knifefree::WhyWord(mine.why));
        break;
    case knifefree::Event::kCaught:
    case knifefree::Event::kDrawn:
        Log("Knife free: the %s hand has the knife again, taken %s %.2f s after it was let go of, %.0f cm from it (its hold %s)%s", hand,
            mine.from == Where::kAir ? "out of the air" : mine.from == Where::kStuck ? "from where it was stuck" : "off the ground", after,
            static_cast<double>(std::fmin(s.reach[mine.hand], 9.0f)) * 100.0, g_kf.st.up ? "blade up" : "as ever",
            mine.event == knifefree::Event::kDrawn ? ": key 6 held, for the game has his gun" : "");
        break;
    case knifefree::Event::kTaken:
        Log("Knife free: the %s hand took the knife %s (its hold %s)", hand, mine.from == Where::kSheathed ? "at its sheath" : "out of the other hand",
            g_kf.st.up ? "blade up" : "as ever");
        break;
    case knifefree::Event::kGunBack:
        Log("Knife free: his gun is the game's weapon again (slot %d), the knife %s", in.gameSlot, knifefree::WhereWord(mine.from));
        break;
    default:
        break;
    }
    knifeup::Hold(s.on && s.second && g_kf.st.up);
    if (mine.clear || (knifefree::Out(was) && !knifefree::Out(g_kf.st.where)))
        KnifeFreeGone();
    const bool none = knifefree::NoHand(g_kf.st, g_knifeHip);
    g_knifeInNoHand.store(none, std::memory_order_relaxed);
    if (none)
        g_knifeInHand = -1;  // (nor in the hand it was in: never "going away" there)
    return o;
}

float KnifeFreeFar(const loose::Frame& f) {
    float d2 = 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float d = g_kf.pose[i * 4 + 3] + static_cast<float>(g_kf.origin[i] - f.origin[i]) - f.eye[i];
        d2 += d * d;
    }
    return std::sqrt(d2);
}
// One of the game's own clips where the knife is (pose: in the world, or with arms in f's arms' space), as loud as it is near.
void KnifeFreeSound(const char* name, const float* pose, const loose::Frame& f, float gain, float pitch, bool arms = false) {
    float to[3];
    for (int i = 0; i < 3; ++i)
        to[i] = pose[i * 4 + 3] - (arms ? 0.0f : static_cast<float>(f.origin[i])) - f.eye[i];
    const float right[3] = {-f.look[2], 0.0f, f.look[0]}, length = knifefree::Length(to);
    const float pan = length > 0.01f ? std::fmax(-0.8f, std::fmin(0.8f, knifefree::Dot(to, right) / length)) : 0.0f;
    sounds::PlayAt(name, pan, gain / (1.0f + 0.12f * std::fmax(0.0f, length - 1.5f)), pitch);
}

// What the knife's way ahead meets: asked each frame it flies, the tip's place kAhead on.
void KnifeFreeAhead(const loose::Frame& f, ULONGLONG now) {
    if (g_kf.cast) {
        ground::SweepHit h;
        const int back = ground::SweepBack(g_kf.cast, h);
        if (back == 1) {
            const bool still = h.hit && (h.what == ground::kTerrain || h.what == ground::kStatic || h.what == ground::kGroup);
            g_kf.face.have = still;
            if (still) {
                std::memcpy(g_kf.face.point, h.point, sizeof(g_kf.face.point));
                std::memcpy(g_kf.face.normal, h.normal, sizeof(g_kf.face.normal));
                const int of = brass::GroundOfPhysics(h.physics);
                g_kf.face.ground = of >= 0 ? of : h.what == ground::kTerrain ? brass::kDirt : brass::kHard;
                g_kf.face.at = now;
            }
        }
        if (back != 0 || now - g_kf.castAt > 400)
            g_kf.cast = 0;
    }
    if (g_kf.cast || !g_kf.haveTip || g_kf.st.where != knifefree::Where::kAir)
        return;
    float from[3], to[3];
    for (int i = 0; i < 3; ++i) {
        from[i] = g_kf.tip[i] - g_kf.tipSpeed[i] * 0.01f;
        to[i] = g_kf.tip[i] + g_kf.tipSpeed[i] * knifefree::kAhead;
    }
    to[1] -= 0.5f * 9.81f * knifefree::kAhead * knifefree::kAhead;
    if (knifefree::Length(g_kf.tipSpeed) < 1.0f || !Finite(from, 3) || !Finite(to, 3))
        return;
    (void)f;
    g_kf.cast = ground::Sweep(from, to, knifestrike::kFlags | 0x20);  // (men not: they have their own way of it)
    g_kf.castAt = now;
}

// It starts, or starts again, as a thing of its own there: at that speed and turn (arms' space).
bool KnifeFreeFly(const float* bone, const float* v, const float* axis, float spin, const loose::Frame& f) {
    const int id = Finite(bone, 12) ? loose::Flick(knifefree::Body(), kLooseKnife, bone, 0, v, axis, spin, f) : 0;
    if (!id)
        return false;
    g_kf.id = id;
    g_kf.have = true, g_kf.haveTip = g_kf.haveWas = false;
    std::memcpy(g_kf.pose, bone, sizeof(g_kf.pose));
    std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
    g_kf.st.where = knifefree::Where::kAir;
    return true;
}
// Its way this frame against the men about it (knifethrown.h): its blade first, it's in him and he dies of it; its handle first, or a friend, or slow: it knocks
// and falls. pose: where it is now, in the world.
void KnifeFreeMen(const float* pose, const loose::Frame& f, ULONGLONG now) {
    static constexpr int kWorld[3] = {0, 0, 0};
    knifefree::Face wall = g_kf.face;
    wall.have = wall.have && now - wall.at <= 400;
    float in[12];
    const stabkillrun::ThrownHit hit = stabkillrun::ThrownStep(g_kf.was, pose, f.dt, g_kf.from, wall, now, in);
    if (hit.what == stabkillrun::ThrownHit::kNothing)
        return;
    g_kf.spent = true;
    const char* const name = "knife_body_loose";  // (the game's own of its knife on a man)
    const float pitch = 0.95f + 0.02f * static_cast<float>(now % 6);
    loose::Remove(g_kf.id);
    g_kf.id = 0;
    if (hit.what == stabkillrun::ThrownHit::kIn) {
        KnifeFreeSound(name, in, f, 1.0f, pitch);
        KnifeRebase(in, kWorld, f.origin, g_kf.pose);
        std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
        g_kf.st.where = knifefree::Where::kStuck;
        g_kf.inMan = true;
        return;
    }
    KnifeFreeSound(name, hit.met.pose, f, std::fmin(0.5f, 0.1f + 0.06f * hit.met.speed), pitch);
    float bone[12], v[3], was[3];
    KnifeRebase(hit.met.pose, kWorld, f.origin, bone);
    for (int i = 0; i < 3; ++i)
        was[i] = f.dt > 1e-4f ? (pose[i * 4 + 3] - g_kf.was[i * 4 + 3]) / f.dt : 0.0f;
    knifethrown::Off(hit.met, was, v);
    const float axis[3] = {bone[0], bone[4], bone[8]};
    if (!KnifeFreeFly(bone, v, axis, 7.0f, f))
        g_kf.st.where = knifefree::Where::kSheathed, g_kf.st.sheathedAt = now, g_kf.have = false;
}
// In a man: where his bones carry it; let go of by them, it falls.
void KnifeFreeInMan(const loose::Frame& f, ULONGLONG now) {
    static constexpr int kWorld[3] = {0, 0, 0};
    float pose[12];
    const char* const falls = stabkillrun::ThrownHeld(now, pose);
    if (!falls) {
        KnifeRebase(pose, kWorld, f.origin, g_kf.pose);
        std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
        return;
    }
    g_kf.inMan = false;
    float bone[12];
    KnifeRebase(g_kf.pose, g_kf.origin, f.origin, bone);
    const float none[3] = {}, axis[3] = {1.0f, 0.0f, 0.0f};
    const bool flies = KnifeFreeFly(bone, none, axis, 0.0f, f);
    Log("Knife free: the knife falls out of him %.1f s after it was let go of: %s", static_cast<double>(now - g_kf.st.outAt) / 1000.0, falls);
    if (!flies)
        g_kf.st.where = knifefree::Where::kSheathed, g_kf.st.sheathedAt = now, g_kf.have = false;
}

// Let go of with its point in the man he has just stabbed: it stays in him, as a thrown one does (bone: in the arms' space). False: it isn't in one.
bool KnifeFreeLeftIn(const float* bone, const loose::Frame& f, ULONGLONG now, int side) {
    static constexpr int kWorld[3] = {0, 0, 0};
    float world[12];
    KnifeRebase(bone, f.origin, kWorld, world);
    if (!stabkillrun::ThrownLeft(now, world))
        return false;
    g_kf.id = 0;
    g_kf.have = g_kf.inMan = g_kf.spent = true, g_kf.haveTip = g_kf.haveWas = false;
    g_kf.landedAt = 0;
    g_kf.face = knifefree::Face{}, g_kf.cast = 0;
    std::memcpy(g_kf.pose, bone, sizeof(g_kf.pose));
    std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
    g_kf.st.where = knifefree::Where::kStuck;
    Log("Knife free: the %s hand let go of the knife in the man it stabbed: it stays in him; back in its sheath in 5 s, or at once at a hand that reaches for it",
        side == 0 ? "left" : "right");
    return true;
}

// Before loose's step (StepLoose): each glove and the knife in its hand kept for the next frame's catch; the knife let go of this frame started from where it is
// in that hand, with its speed and turn; and one that flies held where its point goes in.
void KnifeFreeBefore(const loose::Frame& f, const skin::HandTargets& t) {
    if (!knifefree::On() && g_kf.st.where == knifefree::Where::kNone && !g_kf.haveHeld)
        return;
    float seenFrom[12], origin[3];
    if (!skin::LatestSeenFrom(seenFrom, origin))
        return;
    const ULONGLONG now = GetTickCount64();
    const float* gloves[2] = {t.left ? t.leftPose : nullptr, g_rightSeen ? g_rightFree : nullptr};
    for (int h = 0; h < 2; ++h) {
        g_kf.haveGlove[h] = gloves[h] != nullptr;
        if (gloves[h]) {
            Compose(seenFrom, gloves[h], g_kf.glove[h]);
            g_kf.haveGlove[h] = Finite(g_kf.glove[h], 12);
        }
    }
    const float* rest = knifehand::RestOf(false, !skin::KnifeHandLoose() && !skin::KnifeHandPath());
    if (const int side = g_kf.start; side == 0 || side == 1) {
        g_kf.start = -1;
        float bone[12];
        bool from = false;
        if (g_kf.haveGlove[side]) {
            knifehand::Place(side, g_kf.glove[side], rest, bone);
            from = true;
        } else if (g_kf.haveHeld) {
            KnifeRebase(g_kf.held, g_kf.heldOrigin, f.origin, bone);
            from = true;
        }
        int id = 0;
        const bool scripted = g_knifeFreeStep != nullptr;
        if (from && Finite(bone, 12) && scripted) {
            const KnifeFreeRound& r = *g_knifeFreeStep;
            const float flat = std::sqrt(f.look[0] * f.look[0] + f.look[2] * f.look[2]);
            float v[3] = {flat > 0.1f ? f.look[0] / flat * r.ahead : 0.0f, r.up, flat > 0.1f ? f.look[2] / flat * r.ahead : r.ahead};
            const float axis[3] = {flat > 0.1f ? f.look[2] / flat : 1.0f, 0.0f, flat > 0.1f ? -f.look[0] / flat : 0.0f};
            if (r.at && !KnifeFreeAtMan(r, f, bone, v))
                Log("Knife free test: nobody within 12 m: thrown ahead");
            id = loose::Flick(knifefree::Body(), kLooseKnife, bone, 0, v, axis, r.turns * 6.2832f, f);
        } else if (from && Finite(bone, 12) && KnifeFreeLeftIn(bone, f, now, side)) {
            g_kf.haveHeld = false;
            return;
        } else if (from && Finite(bone, 12)) {
            id = loose::ReleaseBy(knifefree::Body(), kLooseKnife, bone, 0, f, side);
        }
        if (id) {
            g_kf.id = id;
            g_kf.have = true, g_kf.haveTip = g_kf.haveWas = g_kf.spent = g_kf.inMan = false;
            for (int i = 0; i < 3; ++i)
                g_kf.from[i] = bone[i * 4 + 3] + static_cast<float>(f.origin[i]);
            g_kf.landedAt = 0;
            g_kf.face = knifefree::Face{}, g_kf.cast = 0;
            std::memcpy(g_kf.pose, bone, sizeof(g_kf.pose));
            std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
            float middle[3] = {}, v[3] = {}, reach = 0.0f;
            loose::Middle(id, f, middle, v, reach);
            Log("Knife free: the %s hand let go of the knife: it flies at %.1f m/s (loose #%d); back in its sheath in 5 s, or at once at a hand that reaches for it", side == 0 ? "left" : "right",
                static_cast<double>(knifefree::Length(v)), id);
        } else {
            g_kf.st.where = knifefree::Where::kNone;  // (it stays: in the hand again from the next frame)
            Log("Knife free: the %s hand opened and the knife stays in it: %s", side == 0 ? "left" : "right", knifefree::WhyWord(knifefree::Why::kLost));
        }
        g_kf.haveHeld = false;
        return;
    }
    g_kf.haveHeld = false;
    if (g_knifeInHand >= 0 && !g_knifeMachete && g_kf.haveGlove[g_knifeInHand]) {
        knifehand::Place(g_knifeInHand, g_kf.glove[g_knifeInHand], rest, g_kf.held);
        std::memcpy(g_kf.heldOrigin, f.origin, sizeof(g_kf.heldOrigin));
        g_kf.haveHeld = Finite(g_kf.held, 12);
    }
    if (g_kf.st.where != knifefree::Where::kAir || !g_kf.have || !g_kf.id)
        return;
    KnifeFreeAhead(f, now);
    float world[12], stuck[12];
    static constexpr int kWorld[3] = {0, 0, 0};
    KnifeRebase(g_kf.pose, g_kf.origin, kWorld, world);
    if (g_kf.haveTip && g_kf.face.have && now - g_kf.face.at <= 400 && knifefree::Sticks(g_kf.face, world, g_kf.tipSpeed, f.dt, stuck)) {
        loose::Remove(g_kf.id);
        g_kf.id = 0;
        KnifeRebase(stuck, kWorld, f.origin, g_kf.pose);
        std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
        g_kf.st.where = knifefree::Where::kStuck;
        const float speed = knifefree::Length(g_kf.tipSpeed);
        const bool wood = g_kf.face.ground == brass::kWood;
        char name[40];
        sprintf_s(name, "land_%s_v%d_loose", wood ? "wood" : "dirt", static_cast<int>(now % 4));
        KnifeFreeSound(name, stuck, f, std::fmin(1.0f, 0.35f + 0.08f * speed), wood ? 1.35f : 1.2f);
        Log("Knife free: its point went in at %.1f m/s (%s), %.1f m from the eye: it stays there", static_cast<double>(speed), brass::kGroundNames[g_kf.face.ground],
            static_cast<double>(KnifeFreeFar(f)));
    }
}

// After it (HostAfterStep): where the knife is now, its landings heard, and its place in the hosted list. How many are in it.
int KnifeFreeHosted(const loose::Result& r, const loose::Frame& f, skin::HostedPose* poses, uint32_t* kinds, int n) {
    using knifefree::Where;
    if (!knifefree::Out(g_kf.st.where))
        return n;
    const ULONGLONG now = GetTickCount64();
    if (g_kf.inMan && g_kf.st.where == Where::kStuck)
        KnifeFreeInMan(f, now);
    if (g_kf.id && r.poses >= 0) {
        bool found = false;
        for (int k = 0; k < r.poses && !found; ++k)
            if (r.pose[k].id == g_kf.id && Finite(r.pose[k].bone, 12)) {
                std::memcpy(g_kf.pose, r.pose[k].bone, sizeof(g_kf.pose));
                std::memcpy(g_kf.origin, f.origin, sizeof(g_kf.origin));
                found = true;
                if (g_kf.st.where == Where::kAir && knifefree::Lying(r.pose[k].resting, now - g_kf.st.outAt, g_kf.haveTip ? knifefree::Length(g_kf.tipSpeed) : 9.0f)) {
                    g_kf.st.where = Where::kLies;
                    Log("Knife free: it lies %.1f m from the eye, %.1f s after it was let go of", static_cast<double>(KnifeFreeFar(f)),
                        static_cast<double>(now - g_kf.st.outAt) / 1000.0);
                }
            }
        for (int k = 0; k < r.gone; ++k)
            found = found && r.goneId[k] != g_kf.id;
        if (!found) {
            Log("Knife free: the knife is back in its sheath: %s", knifefree::WhyWord(knifefree::Why::kLost));
            g_kf.id = 0;
            KnifeFreeGone();
            g_kf.st.where = Where::kSheathed, g_kf.st.sheathedAt = now;
            return n;
        }
        float tip[3];
        knifehand::Transform(g_kf.pose, knifehand::kTip, tip);
        for (int i = 0; i < 3; ++i) {
            tip[i] += static_cast<float>(g_kf.origin[i]);
            g_kf.tipSpeed[i] = g_kf.haveTip && f.dt > 1e-4f ? (tip[i] - g_kf.tip[i]) / f.dt : 0.0f;
            g_kf.tip[i] = tip[i];
        }
        g_kf.haveTip = Finite(g_kf.tip, 3) && Finite(g_kf.tipSpeed, 3);
        for (int k = 0; k < r.hits; ++k) {
            const loose::Hit& hit = r.hit[k];
            if (hit.id != g_kf.id || hit.gainDb < -18.0f || now - g_kf.landedAt < 60)
                continue;
            g_kf.landedAt = now;
            // (A knife on stone or iron rings; on soft ground a dull small thing.)
            const bool soft = g_kf.face.have && knifefree::Soft(g_kf.face.ground) && g_kf.face.ground != brass::kWood;
            char name[40];
            if (soft)
                sprintf_s(name, "land_%s_v%d_loose", g_kf.face.ground == brass::kGrass ? "grass" : "dirt", static_cast<int>(now % 4));
            else
                sprintf_s(name, "hit_metal_v%d_loose", static_cast<int>(now % 5));
            KnifeFreeSound(name, g_kf.pose, f, std::fmin(1.0f, 0.3f + 0.12f * hit.speed), soft ? 1.3f : 1.15f, true);
        }
        float world[12];
        static constexpr int kWorld[3] = {0, 0, 0};
        KnifeRebase(g_kf.pose, g_kf.origin, kWorld, world);
        if (g_kf.haveWas && !g_kf.spent && g_kf.st.where == Where::kAir)
            KnifeFreeMen(world, f, now);
        std::memcpy(g_kf.was, world, sizeof(g_kf.was));
        g_kf.haveWas = g_kf.id != 0 && !g_kf.spent;
    }
    if (!g_kf.have || n >= hostrules::kMostHosted)
        return n;
    poses[n].kind = KnifeKept();
    poses[n].keep = poses[n].both = true;
    std::memcpy(poses[n].bone, g_kf.pose, sizeof(poses[n].bone));
    std::memcpy(poses[n].origin, g_kf.origin, sizeof(poses[n].origin));
    kinds[n] = poses[n].kind;
    return n + 1;
}

// Once the hands' gates have run (Update, after NowKnifeAway): the knife up and in no hand, both hands the player's own, the game's knife drawn nowhere.
void KnifeFreeHands(skin::HandTargets& t) {
    if (!g_knifeInNoHand.load(std::memory_order_relaxed))
        return;
    g_knifeInHand = -1;
    t.knifeHand = -1;
    t.knifeHide = t.hideKnife = t.emptyHands = true;
}
