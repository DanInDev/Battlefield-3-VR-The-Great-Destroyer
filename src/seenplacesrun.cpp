#include "seenplacesrun.h"

#include <windows.h>

#include <d3d11.h>

#include "gripicon.h"
#include "gripicon_run.h"
#include "log.h"
#include "seenplacesdesk.h"
#include "seenplacesdraw.h"

namespace {

using namespace seenplaces;

constexpr unsigned long long kWantedMs = 500;  // no fan cast for so long (a menu, a film, a seat): no looks

bool Wanted() {
    const Desk& d = TheDesk();
    if (!d.On())
        return false;
    const unsigned long long at = d.askedAt.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at < kWantedMs;
}

struct Tally {  // since the last count's line (the drawing thread's)
    uint32_t looks = 0, back = 0, late = 0, worst = 0, no = 0, lost = 0;
    const char* why = nullptr;
} g_tally;
uint32_t g_serial[2] = {};
unsigned long long g_waits = 0;  // since when no look has come of what was asked
bool g_waitsSaid = false;

// A face let through, or held for what's drawn behind it: the first time for each, one line in two seconds.
void SayFace(const Said& t, bool held, unsigned long long now) {
    static uint32_t s_serial[2] = {};
    static unsigned long long s_at[2] = {};
    if (t.serial == s_serial[held] || now - s_at[held] <= 2000)
        return;
    const uint32_t more = t.serial - s_serial[held] - 1;
    s_serial[held] = t.serial, s_at[held] = now;
    char behind[64] = "nothing drawn within 80 cm straight behind it", others[64] = "";
    if (t.behind < kBehindFar)
        std::snprintf(behind, sizeof(behind), "the next thing drawn %.1f cm behind it", static_cast<double>(t.behind * 100.0f));
    if (more)
        std::snprintf(others, sizeof(others), " (and %u more faces since the last line)", more);
    Log("Seen places: %s: %s, %s, material %d, at %.2f %.2f %.2f, facing %.2f %.2f %.2f, %s%s",
        !held       ? "nothing is drawn where the gun or a hand was stopped: it goes on there"
        : t.lowered ? "a floor's shape stands over what's drawn of it: the gun and the hands lie on what's drawn"
                    : "nothing is drawn at this face, but close behind it is something with no shape of its own: it stops the gun and the hands as before",
        t.name[0] ? t.name : "its name not known", t.group ? "a group of meshes" : "a thing of its own", t.material, static_cast<double>(t.at[0]), static_cast<double>(t.at[1]), static_cast<double>(t.at[2]),
        static_cast<double>(t.normal[0]), static_cast<double>(t.normal[1]), static_cast<double>(t.normal[2]), behind, others);
}

void Say(unsigned long long now) {
    static unsigned long long s_logAt = 0;
    Said t, held;
    Told told;
    {
        Desk& d = TheDesk();
        std::unique_lock lock(d.mutex, std::try_to_lock);
        if (!lock)
            return;
        t = d.said, held = d.held, told = d.told;
    }
    SayFace(t, false, now);
    if (TheDesk().log.load(std::memory_order_relaxed))
        SayFace(held, true, now);
    if (TheDesk().log.load(std::memory_order_relaxed) && now - s_logAt > 5000) {
        s_logAt = now;
        const Told& c = told;
        Log("Seen places: %u looks at an eye's depth, %u back, %.1f looks later on average (%u at the most), %u not made%s%s, %u lost; in all: %u planes' looks, places drawn %u, not drawn %u (%u stop again), "
            "%u not believed (no world in the picture), %u rays let on, %u held for what's drawn behind",
            g_tally.looks, g_tally.back, g_tally.back ? static_cast<double>(g_tally.late) / g_tally.back : 0.0, g_tally.worst, g_tally.no, g_tally.why ? ": " : "", g_tally.why ? g_tally.why : "", g_tally.lost, c.looks,
            c.drawn, c.open, c.again, c.unsure, c.passed, c.kept);
        g_tally = Tally{};
    }
}

void EyePicture(ID3D11DeviceContext* ctx, int eye, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane, bool own) {
    if (!ctx || !Wanted() || ctx->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        return;
    const unsigned long long now = GetTickCount64();
    seenplacesdraw::Start();
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    const char* why = nullptr;
    const bool ready = seenplacesdraw::Ready(device, &why);
    if (device)
        device->Release();
    static bool s_said = false;
    if ((ready || why) && !s_said) {
        s_said = true;
        if (ready)
            Log("Seen places: each eye's depth is asked whether anything is drawn where the gun or a hand is stopped");
        else
            Log("Seen places: not to be known, every wall stops the gun and the hands as before: %s", why);
    }
    if (!ready)
        return;
    Desk& d = TheDesk();
    static Looked s_back;
    int ago = 0;
    for (int i = 0; i < 4 && seenplacesdraw::Back(ctx, s_back, &ago); ++i) {
        ++g_tally.back, g_tally.late += static_cast<uint32_t>(ago), g_tally.worst = (std::max)(g_tally.worst, static_cast<uint32_t>(ago));
        std::lock_guard lock(d.mutex);  // (the game's thread holds it for some tens of microseconds at the most)
        if (d.backs < Desk::kBacks)
            d.back[d.backs++] = s_back;
        else
            ++g_tally.lost;
    }
    static Asked s_asked;
    {
        std::lock_guard lock(d.mutex);
        if (d.asked.serial == g_serial[eye] || !d.asked.n)
            s_asked.n = 0;
        else
            s_asked = d.asked, g_serial[eye] = d.asked.serial;
    }
    if (s_asked.n > 0) {
        const char* no = own ? nullptr : "the picture's own camera wasn't found";
        if (own && seenplacesdraw::Look(ctx, eye, camera, depth, nearPlane, farPlane, s_asked, &no)) {
            ++g_tally.looks, g_waits = 0;
        } else {
            ++g_tally.no, g_tally.why = no;
            if (!g_waits)
                g_waits = now;
            if (now - g_waits > 10000 && !g_waitsSaid) {
                g_waitsSaid = true;
                Log("Seen places: no look at the depth for 10 s (%s): what isn't drawn stops the gun and the hands meanwhile (said once)", no ? no : "not known why");
            }
        }
    }
    if (eye == 1)
        Say(now);
}

}  // namespace

namespace seenplaces {

bool On() { return TheDesk().On(); }

void ReadWord(char* text) {
    const Word w = Take(text);
    Desk& d = TheDesk();
    gripicon::AlsoEyes(EyePicture, Wanted);
    d.log.store(w.log, std::memory_order_relaxed);
    if (d.on.exchange(w.on) != w.on) {
        d.forget.store(true, std::memory_order_relaxed);
        Log("Seen places: %s", w.on ? "what isn't drawn doesn't stop the gun or the hands (seenplaces 1)" : "what isn't drawn stops the gun and the hands as before, but for the walls known by name or material (seenplaces 0)");
    }
}

}  // namespace seenplaces
