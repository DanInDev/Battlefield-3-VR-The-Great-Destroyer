// The thrown knife against the men, in the game (knifethrown.h has the rules; weapon.txt "knifefree"). Part of stabkillrun.cpp, inside its namespace: who may
// die of it, the asking and the call on the server's thread are the stab's own (stabkill.h Judge, Ask, GameTick); "knifestab 0", or its code not as read: it
// kills nobody and only knocks. The frame's thread, called from knifefreerun.inl with the knife in the world.

namespace {

Dying g_thrown[2];
struct ThrownIn {
    knifethrown::Hold hold;
    uint32_t entity = 0;
    knifehit::Man drawn;       // the man as the game draws him, as last found: his joints are his body's after he's dead too, if anything there is
    uint32_t drawnVt = 0;
    knifestab::BoneMap map;
    bool fails = false;        // he didn't die of it
    bool left = false;         // let go of in him after a stab (ThrownLeft): his dying is the stab's own
    uint64_t since = 0;
} g_in;
// Whoever the knife in a hand stabbed last, as he was drawn then: once he's dead nothing leads to his joints any more.
struct {
    ThrownIn man;
    float middle[knifestab::kParts][3] = {};
    bool part[knifestab::kParts] = {};
} g_stabbed;
constexpr uint64_t kLeftMs = 3000;       // after the stab: the knife let go of may be in him still
constexpr uint64_t kLeftDiesMs = 1000;   // ... and he's dead by then, or it falls out of him
constexpr float kLeftIn = 0.01f;         // m its point is in him, at least
struct ThrownMan {
    uint32_t entity = 0;
    knifestab::BoneMap map;
} g_thrownMen[knifestab::kMost];
int g_thrownCount = 0;
uint64_t g_thrownAt = 0;
constexpr uint64_t kThrownListMs = 60;
constexpr float kThrownAbout = 4.5f, kThrownNear = 1.6f, kThrownUp = 2.6f;  // m from the knife: the men listed, the ones looked at

void ThrownList(const float* at, uint64_t now) {
    if (g_thrownAt && now - g_thrownAt < kThrownListMs)
        return;
    g_thrownAt = now;
    knifehit::Man men[knifestab::kMost];
    const int n = knifereact::MenAbout(at, kThrownAbout, men, knifestab::kMost, &g_share);
    ThrownMan was[knifestab::kMost];
    std::memcpy(was, g_thrownMen, sizeof(was));
    const int wasCount = g_thrownCount;
    g_thrownCount = n;
    for (int i = 0; i < n; ++i) {
        g_thrownMen[i] = ThrownMan{};
        g_thrownMen[i].entity = men[i].entity;
        for (int k = 0; k < wasCount; ++k)
            if (was[k].entity == men[i].entity)
                g_thrownMen[i].map = was[k].map;
    }
}

void Stabbed(const Body& b, uint64_t now) {
    g_stabbed = {};
    if (!knifefree::On())
        return;
    ThrownIn& s = g_stabbed.man;
    s.entity = b.man.entity, s.map = b.map, s.since = now;
    s.drawnVt = knifereact::DrawnMan(b.man, s.drawn);
    for (int p = 0; p < knifestab::kParts; ++p)
        if ((g_stabbed.part[p] = b.flesh.part[p].on))
            knifethrown::PartMiddle(b.flesh.part[p], g_stabbed.middle[p]);
}

// Those hit by it and not dead yet.
void ThrownDie(uint64_t now) {
    for (Dying& t : g_thrown) {
        if (!t.k.on)
            continue;
        knifehit::Man m;
        const bool known = knifereact::ReadMan(t.k.entity, m), alive = known && m.health > 0.0f;
        for (int k = 0; k < 3 && known; ++k)
            t.stab.point[k] = t.rel[k] + m.at[k];
        Answer a;
        const bool back = t.k.called && Answered(t.serial, a);
        const Do what = knifestab::KillStep(t.k, now, 0, known, alive, !back ? 0 : !a.made ? -1 : a.after > 0.0f ? 2 : 1);
        const double ms = static_cast<double>(Ms(t.in, back ? a.at : Now()));
        const bool his = g_in.hold.on && g_in.entity == t.k.entity;
        switch (what) {
        case Do::kCall: Ask(t, now); break;
        case Do::kKilled:
            Log("Knife thrown: %s: killed by the game's own takedown damage %.0f ms after the blade was in (his health %.0f before it, %.0f after; the call took %.2f ms)",
                t.who, ms, static_cast<double>(a.before), static_cast<double>(a.after), static_cast<double>(a.micros) / 1000.0);
            break;
        case Do::kLives:
            g_in.fails = g_in.fails || his;
            Log("Knife thrown: %s: STILL ALIVE after the game's own takedown damage (health %.0f before, %.0f after): the mission keeps him", t.who,
                static_cast<double>(a.before), static_cast<double>(a.after));
            break;
        case Do::kGone: Log("Knife thrown: %s: dead or gone %.0f ms after, before the game's damage was called", t.who, ms); break;
        case Do::kLost:
            Withdraw(t.serial);
            g_in.fails = g_in.fails || his;
            Log("Knife thrown: %s: NOT killed: %s", t.who, !back ? "the game's server thread didn't take it up in 0.4 s" :
                a.late ? "taken up too late, or for another life of yours" : stabkill::WhyWord(a.why));
            break;
        default: break;
        }
    }
}

}  // namespace

ThrownHit ThrownStep(const float* was, const float* pose, float dt, const float* from, const knifefree::Face& wall, uint64_t now, float* out) {
    ThrownHit hit;
    const float guard[3] = {pose[3], pose[7], pose[11]};
    ThrownList(guard, now);
    knifethrown::Met best;
    knifestab::Flesh flesh, bestFlesh;
    knifehit::Man man, drawn, bestMan, bestDrawn;
    knifestab::Bones bones = knifestab::Bones::kNone;
    uint32_t bestVt = 0;
    int who = -1;
    for (int i = 0; i < g_thrownCount; ++i) {
        ThrownMan& t = g_thrownMen[i];
        if (!knifereact::ReadMan(t.entity, man) || !man.live || !(man.health > 0.0f))
            continue;
        if (!(std::hypot(man.at[0] - guard[0], man.at[2] - guard[2]) < kThrownNear) || !(std::fabs(man.at[1] - guard[1]) < kThrownUp))
            continue;
        const uint32_t v = knifereact::DrawnMan(man, drawn);
        const knifestab::Bones b = knifestab::FleshOf(g_read, man, knifereact::ManBones(t.entity), g_share, t.map, flesh, &drawn, v);
        const knifethrown::Met m = knifethrown::Meets(flesh, was, pose, dt);
        if (!m.met || (best.met && m.share >= best.share))
            continue;
        best = m, bestFlesh = flesh, bestMan = man, bestDrawn = drawn, bestVt = v, bones = b, who = i;
    }
    if (who < 0)
        return hit;
    if (knifethrown::Behind(wall, from, best.at)) {
        if (SayOnce(bestMan.entity, kSayNo + 50))
            Log("Knife thrown: a wall is between it and the man behind it: nothing of him met");
        return hit;
    }
    const uint32_t own = static_cast<uint32_t>(god::PlayerServerSoldier());
    stabkill::Who w;
    const uint64_t tick = g_tickAt.load(std::memory_order_relaxed);
    const bool ticking = (now >= tick ? now - tick : 0) < 500, prompt = g_firePrompt.load(std::memory_order_relaxed);
    const Why why = On() ? stabkill::Judge(g_read, g_addr, own, bestMan.entity, g_words.unarmed, w) : Why::kNone;
    char text[320];
    std::snprintf(text, sizeof(text), "the thrown knife's %s at %.1f m/s into %s %s (%s, %s, health %.0f, side %d and yours %d), %.1f m from where it was let go of",
                  best.blade ? "blade" : "handle", static_cast<double>(best.speed), why == Why::kNone ? "an enemy's" : why == Why::kFriend ? "a friend's" : "a man's",
                  knifestab::PartWord(best.part), poseread::PoseName(bestMan.pose), knifestab::BonesWord(bones), static_cast<double>(w.health), w.team, w.ownTeam,
                  static_cast<double>(std::hypot(best.at[0] - from[0], best.at[1] - from[1], best.at[2] - from[2])));
    const char* no = !best.blade          ? "its handle came first"
                     : best.speed < knifethrown::kKillSpeed ? "too slow to go in"
                     : !On()              ? "the stab that kills is off (weapon.txt knifestab), or the game's code isn't as read"
                     : g_words.look       ? "\"knifestab look\": nothing of the game's is called"
                     : why != Why::kNone  ? stabkill::WhyWord(why)
                     : prompt             ? "the game waits for its Fire at a prompt"
                     : !ticking           ? "the game's server thread hasn't been heard of for half a second"
                     : g_thrown[0].k.on && g_thrown[1].k.on ? "two are dying of it still"
                                          : nullptr;
    hit.met = best;
    hit.share = best.share;
    if (no) {
        hit.what = ThrownHit::kKnock;
        Log("Knife thrown: %s: it knocks against him and falls: %s", text, no);
        return hit;
    }
    hit.what = ThrownHit::kIn;
    knifethrown::In(bestFlesh, best, out);
    g_in = ThrownIn{};
    g_in.entity = bestMan.entity, g_in.since = now;
    if (bones == knifestab::Bones::kDrawn)
        g_in.drawn = bestDrawn, g_in.drawnVt = bestVt;
    knifethrown::Put(g_in.hold, bestFlesh, best.part, out);
    Dying& t = g_thrown[g_thrown[0].k.on ? 1 : 0];
    t = Dying{};
    t.in = Now();
    for (int i = 0; i < 3; ++i) {
        t.stab.point[i] = best.at[i];
        t.rel[i] = best.at[i] - bestMan.at[i];
        t.stab.way[i] = -out[i * 4 + 1];
    }
    t.stab.part = best.part, t.stab.speed = best.speed;
    std::memcpy(t.who, text, sizeof(t.who));
    knifestab::KillBegin(t.k, bestMan.entity, now, now, false, 0, 0);
    ThrownDie(now);
    return hit;
}

const char* ThrownHeld(uint64_t now, float* pose) {
    ThrownDie(now);
    if (!g_in.hold.on)
        return "nothing holds it";
    knifehit::Man m, d;
    const bool known = knifereact::ReadMan(g_in.entity, m), alive = known && m.live && m.health > 0.0f;
    if (alive)
        if (const uint32_t v = knifereact::DrawnMan(m, d))
            g_in.drawn = d, g_in.drawnVt = v;
    if (alive && g_in.left && now - g_in.since > kLeftDiesMs)
        g_in.fails = true;
    knifethrown::Falls f = g_in.fails ? knifethrown::Falls::kLives : knifethrown::Falls::kUnread;
    if (!g_in.fails && g_in.drawnVt) {
        // (His joints as he's drawn, wherever his body has gone since: about where the knife was, not about where he stood.)
        knifehit::Man at = g_in.drawn;
        if (!alive)
            std::memcpy(at.at, g_in.hold.at, sizeof(at.at));
        knifestab::Joints j;
        knifestab::Flesh h;
        const bool bones = knifestab::ReadJoints(g_read, at, g_in.drawnVt, g_in.map, j, nullptr, nullptr, true) == knifestab::Bones::kDrawn;
        if (bones)
            knifestab::Clothe(j, h);
        f = knifethrown::Follow(g_in.hold, h, bones, !alive, now, pose);
    }
    if (f == knifethrown::Falls::kNo)
        return nullptr;
    g_in.hold.on = false;
    return knifethrown::FallsWord(f);
}

bool ThrownLeft(uint64_t now, const float* pose) {
    ThrownIn s = g_stabbed.man;
    if (!s.entity || !s.drawnVt || now - s.since > kLeftMs)
        return false;
    knifehit::Man m, d;
    const bool known = knifereact::ReadMan(s.entity, m), alive = known && m.live && m.health > 0.0f;
    if (alive && now - s.since > kLeftDiesMs)
        return false;
    if (alive)
        if (const uint32_t v = knifereact::DrawnMan(m, d))
            s.drawn = d, s.drawnVt = v;
    knifehit::Man at = s.drawn;
    if (!alive)
        for (int i = 0; i < 3; ++i)
            at.at[i] = pose[i * 4 + 3];
    knifestab::Joints j;
    knifestab::Flesh h;
    if (knifestab::ReadJoints(g_read, at, s.drawnVt, s.map, j, nullptr, nullptr, true) != knifestab::Bones::kDrawn)
        return false;
    knifestab::Clothe(j, h);
    float tip[3], middle[3];
    int part = 0;
    knifehand::Transform(pose, knifehand::kTip, tip);
    if (!(knifestab::Outside(h, tip, &part) < -kLeftIn))
        return false;
    s.left = true;
    g_in = s;
    knifethrown::Put(g_in.hold, h, part, pose);
    // (He may have fallen before the hand opened: his joints lower than at the stab are a falling body's, however still they lie by now.)
    knifethrown::PartMiddle(h.part[part], middle);
    if (!alive && g_stabbed.part[part] && g_stabbed.middle[part][1] - middle[1] >= knifethrown::kFellBy) {
        g_in.hold.dead = g_in.hold.fell = true;
        g_in.hold.deadAt = now;
    }
    g_stabbed = {};
    return true;
}

void ThrownOver() {
    g_in.hold.on = false;
}
void ThrownPending(uint64_t now) {
    if (g_thrown[0].k.on || g_thrown[1].k.on)
        ThrownDie(now);
}

bool ThrownNearest(const float* from, float metres, float* at) {
    knifehit::Man men[knifestab::kMost];
    const int n = knifereact::MenAbout(from, metres, men, knifestab::kMost, &g_share);
    float best = 1e9f;
    for (int i = 0; i < n; ++i) {
        const float d = std::hypot(men[i].at[0] - from[0], men[i].at[2] - from[2]);
        if (d >= best || d < 1.0f)
            continue;
        best = d;
        knifestab::Joints j;
        knifestab::Flesh h;
        knifestab::Posed(men[i], g_share, j);
        knifestab::Clothe(j, h);
        knifethrown::PartMiddle(h.part[knifestab::kTorso], at);
    }
    return best < 1e8f;
}
