// The solid world's judge's rays (weapon.txt "solidjudge", src/solidjudgerun.cpp), a part of src/ground.cpp: on the game's thread once a step, after everybody else's and on top of their
// time. Over what's solid and drawn: the game's detail shapes and what its physics doesn't know (solidprops.h), on through the walls nobody sees (unseenwall.h) and what nothing is drawn of
// (seenplaces.h: what the picture's rule has found so far, only read here, so the rules' own looking isn't turned by the judge's asking).
std::atomic<void (*)(ground::JudgeRays&)> g_judge{nullptr};
std::atomic<int> g_judgeFaults{0};
ULONGLONG g_judgeRest = 0;  // (the game's thread's own: no rays of its own till then)

class JudgeRays : public ground::JudgeRays {
public:
    explicit JudgeRays(uint32_t world) : world_(world) {}
    bool faulted = false;
    void Round(const float* lo, const float* hi) override {
        props_ = solidpropsrun::g_on.load(std::memory_order_relaxed) && solidpropsrun::g_centreAt && solidpropsrun::g_finder.Round(lo, hi) > 0;
    }
    bool Cast(const float* from, const float* to, ground::SweepHit& h, int& prop) override {
        h = ground::SweepHit{}, prop = -1;
        if (faulted)
            return false;
        const float way[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
        const float len = std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
        if (!(len > 1e-5f) || !(len < 50.0f))
            return true;
        const LARGE_INTEGER begun = Now();
        const float unit[3] = {way[0] / len, way[1] / len, way[2] / len};
        Request q = Ask(from, to, 0xB5);
        float at = 0.0f;
        for (int n = 0; n < 6; ++n) {
            const ::Cast c = CastOne(world_, q);
            if (Lost(c) || c.result != kHitIt)
                break;
            float along = at + (1.0f - at) * c.along;
            const bool level = c.what == ground::kGroup || c.what == ground::kStatic;
            // (From inside a thing its far side, a wall nobody sees, a face nothing's drawn at: on past it. One with something drawn close behind that has no shape of its own there is that
            // thing's, a floor's as low as what's drawn: CastDrawn's own way.)
            bool on = !(c.normal[0] * way[0] + c.normal[1] * way[1] + c.normal[2] * way[2] < 0.0f) || UnseenWall(c);
            float lower = 0.0f, behind = FLT_MAX;
            if (bool sure = false; !on && level && g_seen.Open(c.entity, c.point, c.normal, behind, sure)) {
                on = Reaches(c, unit, behind);
                lower = on ? 0.0f : seenplaces::Lower(c.normal, unit, behind, sure);
                along += lower / len;
                if (faulted || (!on && along > 1.0f))
                    break;
            }
            if (on) {
                at = along + 0.002f / len;
                if (!(at < 1.0f))
                    break;
                for (int i = 0; i < 3; ++i)
                    q.from[i] = from[i] + way[i] * at;
                continue;
            }
            h.hit = true, h.along = along, h.what = c.what, h.entity = c.entity, h.material = c.index, h.physics = c.physics;
            for (int i = 0; i < 3; ++i)
                h.point[i] = c.point[i] + unit[i] * lower, h.normal[i] = c.normal[i];
            break;
        }
        solidprops::Met m;
        int thing = -1;
        if (props_ && !faulted && solidpropsrun::g_finder.Ray(from, to, h.hit ? h.along : 1.0f, m, thing) && m.normal[0] * way[0] + m.normal[1] * way[1] + m.normal[2] * way[2] < 0.0f) {
            h = ground::SweepHit{};
            h.hit = true, h.along = m.along, h.what = ground::kStatic;
            for (int i = 0; i < 3; ++i)
                h.point[i] = from[i] + way[i] * m.along, h.normal[i] = m.normal[i];
            prop = solidpropsrun::g_finder.At(thing).mesh;
        }
        h.micros = Since(begun);
        micros += h.micros, ++rays;
        return !faulted;
    }
    void Name(const ground::SweepHit& h, int prop, char (&name)[96]) override {
        name[0] = 0;
        if (prop >= 0)
            std::snprintf(name, sizeof(name), "%s", solidprops::data::kMeshes[prop].called);
        if (prop >= 0 || faulted || (h.what != ground::kGroup && h.what != ground::kStatic) || !Pointer(h.entity))
            return;
        // (In a group of meshes the detail shapes' hit doesn't say which part it is, the coarse ones' at the same place does: NothingDrawn's own way.)
        const bool group = h.what == ground::kGroup;
        float from[3], to[3];
        for (int i = 0; i < 3; ++i)
            from[i] = h.point[i] + h.normal[i] * 0.05f, to[i] = h.point[i] - h.normal[i] * 0.10f;
        const ::Cast c = CastOne(world_, Ask(from, to, group ? 0xB4 : 0xB5));
        if (!Lost(c) && c.result == kHitIt && c.entity == h.entity)
            g_unseen.NameOf(c.entity, group, c.part, name);
    }
    // What the rules stop at and Cast doesn't: a soldier, a body (solid.h's StopsAsSoldier), his own floor where only the coarse shapes have it and a thing with no other (allsolid.h).
    bool Other(const float* from, const float* to, uint32_t self, ground::SweepHit& h) override {
        h = ground::SweepHit{};
        if (faulted)
            return false;
        const LARGE_INTEGER begun = Now();
        const float way[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]}, len = std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
        const auto take = [&](const ::Cast& c) {
            h.hit = true, h.what = c.what, h.entity = c.entity, h.material = c.index, h.along = c.along;
            std::memcpy(h.point, c.point, sizeof(h.point)), std::memcpy(h.normal, c.normal, sizeof(h.normal));
        };
        const auto against = [&](const ::Cast& c) { return c.normal[0] * way[0] + c.normal[1] * way[1] + c.normal[2] * way[2] < 0.0f; };
        if (len > 1e-5f && len < 50.0f) {
            Request q = Ask(from, to, 0x95);
            for (int n = 0; n < 4; ++n) {
                const ::Cast c = CastOne(world_, q);
                if (Lost(c) || c.result != kHitIt)
                    break;
                if ((c.what == ground::kBody || (c.what == ground::kCharacter && self && c.entity != self)) && against(c)) {
                    take(c);
                    break;
                }
                const float left[3] = {to[0] - c.point[0], to[1] - c.point[1], to[2] - c.point[2]};
                if (!(left[0] * way[0] + left[1] * way[1] + left[2] * way[2] > 0.003f * len))
                    break;
                for (int i = 0; i < 3; ++i)
                    q.from[i] = c.point[i] + way[i] * 0.002f / len;
            }
            if (!faulted && !h.hit && g_bothLevel.load(std::memory_order_relaxed) > 0) {
                const ::Cast c = CastOne(world_, Ask(from, to, 0xB4));
                if (!Lost(c) && c.result == kHitIt && against(c)) {
                    take(c);
                    const bool single = c.what == ground::kStatic || c.what == ground::kMoving || c.what == ground::kBreakable;
                    if (!g_both.HisFloor(h, GetTickCount64()) && !(single && NoDetail(h)))
                        h = ground::SweepHit{};
                }
            }
        }
        h.micros = Since(begun);
        micros += h.micros, ++rays;
        return !faulted;
    }

private:
    // A fault: this look is over and the judge rests, nobody else's rays (but where the stack's guard is lost: then as everybody's).
    bool Lost(const ::Cast& c) {
        if (c.result != kFaulted)
            return false;
        faulted = true, g_judgeFaults.fetch_add(1, std::memory_order_relaxed);
        g_judgeRest = GetTickCount64() + kRestMs;
        if (c.stackLost)
            Faulted(c);
        return true;
    }
    // Whether what's drawn close behind a face nothing is drawn at has its own shape there: then the ray goes on to that.
    bool Reaches(const ::Cast& c, const float* unit, float behind) {
        const float further = seenplaces::Further(c.normal, unit, behind);
        ::Cast b{};
        b.result = kMissed;
        if (further > 0.0f) {
            Request q{};
            for (int i = 0; i < 3; ++i)
                q.from[i] = c.point[i] + unit[i] * unseenwall::kBehind, q.to[i] = c.point[i] + unit[i] * further;
            q.flags = 0xB5, q.purpose = kForSweep;
            for (int n = 0; n < 3; ++n) {  // (its own far side, met from inside of it, is nothing)
                b = CastOne(world_, q);
                if (Lost(b) || b.result != kHitIt || b.entity != c.entity || b.normal[0] * unit[0] + b.normal[1] * unit[1] + b.normal[2] * unit[2] < 0.0f)
                    break;
                b.result = kMissed;
                for (int i = 0; i < 3; ++i)
                    q.from[i] = b.point[i] + unit[i] * seenplaces::kFarSide;
            }
        }
        return seenplaces::Reaches(c.point, c.normal, behind, b.result == kHitIt, b.point);
    }
    static Request Ask(const float* from, const float* to, uint32_t flags) {
        Request q{};
        std::memcpy(q.from, from, sizeof(q.from)), std::memcpy(q.to, to, sizeof(q.to));
        q.flags = flags, q.purpose = kForSweep;
        return q;
    }
    static LARGE_INTEGER Now() {
        LARGE_INTEGER a;
        QueryPerformanceCounter(&a);
        return a;
    }
    static float Since(const LARGE_INTEGER& a) {
        LARGE_INTEGER b, f;
        QueryPerformanceCounter(&b), QueryPerformanceFrequency(&f);
        return static_cast<float>(static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(f.QuadPart));
    }
    uint32_t world_ = 0;
    bool props_ = false;
};

// (A fault of its own rests it for five seconds; two, and it's not asked again this session.)
void JudgeOnGameThread(uint32_t world) {
    void (*const judge)(ground::JudgeRays&) = g_judge.load(std::memory_order_acquire);
    const ULONGLONG rest = g_restUntil.load(std::memory_order_relaxed);
    if (!judge || GetTickCount64() < g_judgeRest || g_judgeFaults.load(std::memory_order_relaxed) >= 2 || g_dead.load(std::memory_order_relaxed) || (rest && GetTickCount64() < rest))
        return;
    JudgeRays rays(world);
    judge(rays);
}
