#include "tutorial_run.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

#include "ammo.h"
#include "ammozone.h"
#include "beltguns.h"
#include "camera.h"
#include "cardrun.h"
#include "cardplay_run.h"
#include "chargerules.h"
#include "gamebuild.h"
#include "gearsounds.h"
#include "god.h"
#include "handmag.h"
#include "hands.h"
#include "headmove.h"
#include "hudplacerun.h"
#include "input.h"
#include "levelfix.h"
#include "ladder.h"
#include "lidsign.h"
#include "gamebuild1210_levelfix.h"
#include "knifereact.h"
#include "log.h"
#include "mountseat.h"
#include "overlay.h"
#include "pickups.h"
#include "pouch.h"
#include "recoilguns.h"
#include "reload.h"
#include "skin.h"
#include "tankrun.h"
#include "taught.h"
#include "tutorial.h"
#include "tutorialdraw.h"
#include "weaponwords.h"

namespace tutorialrun {
std::atomic<bool> g_up{false}, g_teaching{false};
}

namespace {

using namespace tutorial;

double Now() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}

// ---- What the notes left (any thread; the frame takes them) ----
std::atomic<bool> g_recentered{false}, g_menu{false}, g_clicked{false}, g_clickedM320{false}, g_ring{false}, g_gunSign{false}, g_shotgunSign{false};
std::atomic<int> g_family{0}, g_noGrenade{-1};
// (The render thread's, as every step of the hands and the input.)
XrVector2f g_left{}, g_right{};
int g_grenades = -1, g_grenadeHeld = -1, g_claymores = -1, g_c4 = -1, g_chargeHeld = -1;
bool g_charge = false, g_launcherOpen = false;

// ---- weapon.txt's ----
std::atomic<bool> g_words{true}, g_log{false}, g_anyFirst{false};
int g_testTip = -1, g_testWord = -1;

// ---- The frame's ----
Tips g_tips;
Empties g_empties;
Facts g_facts;
lidsign::Ask g_lidAsk;
struct Kit {  // looked at now and then; anew each life
    unsigned life = ~0u;
    double at = 0.0;
    int guns = 0;
    bool knife = false, launcher = false;
    bool shotgun = false;    // the one the first mission waits for (tutorial.h kAwaited): he has had it, this life
    float health = -1.0f;
    bool hurt = false;       // the health went down, not told yet
    bool hadC4 = false, hadClaymores = false;
} g_kit;
struct Level {
    char name[48] = {};      // "SP_New_York"; "" not known yet
    double lookAt = 0.0;
    int looks = 0;
    bool first = false;
} g_level;
Squeeze g_squeeze[2];
bool g_wasEmpty[2] = {}, g_fromBelly[2] = {};
Shots g_shots;
double g_stepAt = -1.0;
uint32_t g_swapWas = 0;
bool g_swapKnown = false;

// ---- What is drawn ----
struct Drawn {
    bool on = false;         // something is up this frame
    tutorial::Up tip;
    int tipPicture = -1, wordPicture = -1, wordHand = -1;
    float wordAlpha = 0.0f;
    At at = At::kFront;
    int gunHand = -1;
    // The hands off the head and the head's look, in the room.
    bool hand[2] = {};
    float off[2][3] = {}, back[3] = {};
    bool lid = false;        // the feed cover of the machine gun in the hands, this frame
    float lidOff[3] = {};
} g_drawn;
struct Placing {
    int tip = -1;            // whose place it is
    bool byHand = false;
    Stand tipAt, wordAt;
    double wordOf = 0.0;     // the word's own time: another one takes a new place
    bool turned = false;
    float turn = 0.0f;       // the room's to the world's
    double at = 0.0;
    bool done = false;       // placed for this frame
    bool eye[2] = {};
} g_place;
tutorialdraw::Item g_items[tutorialdraw::kMost];
bool g_isTip[tutorialdraw::kMost] = {};
int g_count = 0;
gripicon::Camera g_lastCamera;
bool g_haveCamera = false;

// (The vehicles' are the controller pictures' while those are on: cardplay.h.)
bool Shows(Sign s) { return !(cardplay::Drawn() && cardplay::Replaces(s)) && taught::Show(s); }
// (A tip of the game's own waits for its picture: none of these begins before it. One that is up is seen to its end, and the plain words come as ever.)
const Book kBook{[](Sign s) { return Shows(s) && !(cardplay::Waiting() && !tutorialrun::Up()); }, [](Sign s) { taught::Done(s); }, [](Sign s) { taught::Missed(s); }};

// The level by its sub-levels' names ("Levels/SP_New_York/..."), looked for once a life: a guarded read of the game's own list of them.
void LookForLevel(double now) {
    if (g_level.name[0] || now < g_level.lookAt || !gamebuild::Known())
        return;
    g_level.lookAt = now + (g_level.looks < 15 ? 2.0 : 15.0);
    ++g_level.looks;
    static levelfix::Walk s_walk;
    const levelfix::Addr addresses = gamebuild::Current() == gamebuild::kUpdate1210 ? levelfix::u1210::GameAddr() : levelfix::Addr{};
    const auto read = [](uint32_t a, void* out, size_t size) {
        return a >= 0x10000 && a <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(a, out, size);
    };
    levelfix::WalkSubLevelsInto(read, addresses, s_walk);
    char (&name)[48] = g_level.name;
    for (int i = 0; i < s_walk.count && !name[0]; ++i) {
        const char* n = s_walk.at[i].name;
        while (*n && _strnicmp(n, "SP_", 3) != 0)
            ++n;
        size_t k = 0;
        for (; n[k] && n[k] != '/' && k + 1 < sizeof(name); ++k)
            name[k] = n[k];
        name[k] = 0;
    }
    if (name[0]) {
        g_level.first = _stricmp(name, "SP_New_York") == 0;
        Log("Tips: the level is %s (by its %d sub-levels)%s", name, s_walk.count, g_level.first ? ": the first mission, where the basics are taught" : "");
    } else if (g_level.looks == 15) {
        Log("Tips: the level's name can't be read (%s, %d sub-levels): no basics are taught here", s_walk.read ? "its list was read" : "its list couldn't be read", s_walk.count);
    }
}

const char* SeatName(Seat s) {
    static constexpr const char* kNames[] = {"on foot", "the jet", "the jet's target camera", "the tank", "a mounted gun", "another seat"};
    return kNames[static_cast<int>(s)];
}
Seat SeatNow() {
    const jetseat::Kind jet = mountseat::Jet();
    if (jet != jetseat::Kind::kNone)
        return jet == jetseat::Kind::kBack ? Seat::kJet : Seat::kPod;
    return tankrun::Driving() ? Seat::kTank : mountseat::Seated() ? Seat::kGun : mountseat::InVehicle() || input::OnFoot() == 0 ? Seat::kOther : Seat::kFoot;
}
// "" in play, or why no tip and no word may show.
const char* WhyNot(Seat seat) {
    if (!hands::On())
        return "the mod's hands are off";
    if (seat == Seat::kFoot) {
        if (const char* why = gearsounds::NotInPlay(); *why)
            return why;
        // (MISSION FAILED after a lost fight: his soldier is there, both pictures drawn, black. "FIRE" stood on it 7.5 s: 2026-12-22 04:47:16.)
        if (god::PlayerDead() || hudplace::HudGone(400))
            return "he is dead, or the game's HUD is gone";
    } else if (input::InCutscene()) {
        return "a scripted moment";
    } else if (!god::PlayerClientSoldier() || overlay::LastFramePictures() < 2) {
        return "no soldier, a film or a loading screen";
    } else if (skin::GamePaused()) {
        return "the game is paused";
    }
    if (input::QteAnyLive() || input::KnifePromptLive())
        return "a quick-time event";
    return g_ring.load(std::memory_order_relaxed) ? "a prompt is up" : "";
}

// The slots and the health: twelve times a second is plenty.
void LookAtKit(double now) {
    if (now - g_kit.at < 0.08)
        return;
    g_kit.at = now;
    g_kit.guns = 0, g_kit.knife = g_kit.launcher = false;
    for (int slot = 0; slot < 8; ++slot) {
        if (!ammo::SlotCarried(slot))
            continue;
        const recoilguns::Row* row = ammo::RowInSlot(slot);
        const bool launcher = ammo::LauncherInSlot(slot);
        g_kit.launcher |= launcher;
        g_kit.guns += slot < 2 && row && !launcher && !recoil::Launcher(row->kind);
        const char* const name = ammo::NameInSlot(slot);
        g_kit.knife |= Named(name, "KNIFE"), g_kit.shotgun |= Named(name, kAwaited);
    }
    float health = -1.0f;
    const uintptr_t soldier = god::PlayerClientSoldier();
    if (!soldier || !camera::SafeRead(soldier + 0x20, &health, sizeof(health)) || !std::isfinite(health))  // (god.cpp's kHealth)
        health = -1.0f;
    g_kit.hurt |= g_kit.health > 0.0f && health > 0.0f && health < g_kit.health - 0.5f;
    g_kit.health = health;
}

// The rounds left to fire of the gun in the hands, those the mod keeps in it off: -1 not known.
struct Rounds {
    int loaded = -1, spare = -1;
    Held held = Held::kGun;
};
Rounds RoundsNow() {
    int loaded = 0, spare = 0;
    unsigned which = 0;
    bool have = true;
    HeldIn in;
    in.pistolCounted = ammo::PistolLive(), in.pistolInHand = skin::TrainPistolInHand();
    in.tubeInHand = hands::TubeInHand(), in.tubeCounted = ammo::TubeLive();
    in.at4 = skin::At4Held(), in.aerial = skin::HeldAerial() != nullptr, in.m320Alone = skin::M320AloneHeld(), in.launcher = skin::LauncherInHand();
    const Held held = HeldOf(in);
    switch (held) {
    case Held::kPistol: loaded = ammo::PistolLoaded(), spare = ammo::PistolSpare(); break;
    case Held::kTube: loaded = ammo::TubeCount(), spare = ammo::TubeBelly(); break;
    case Held::kAt4: have = ammo::At4Get(loaded, spare, which); break;
    case Held::kAerial: have = ammo::StingerGet(loaded, spare, which); break;
    case Held::kM320: loaded = ammo::M320AloneLoaded(), spare = ammo::M320AloneSpare(); break;
    case Held::kLauncher: have = ammo::LauncherGet(loaded, spare); break;
    default:
        have = ammo::Get(loaded, spare);
        loaded = LeftToFire(loaded, skin::HeldByHand() || (skin::RifleInHand() && ammo::MagazineSize() >= 5), skin::MagazineOut(), ammo::LiveInChamber());
        break;
    }
    return have ? Rounds{loaded, spare, held} : Rounds{-1, -1, held};
}

// All that a tip's moment may ask for.
void Gather(const Rounds& rounds) {
    Facts& f = g_facts;
    LookAtKit(f.now);
    f.hurt = g_kit.hurt, g_kit.hurt = false;
    static double s_foeAt = -1.0;  // (four times a second: a running man's two metres)
    if (f.now - s_foeAt > 0.25 || f.now < s_foeAt)
        s_foeAt = f.now, f.foeNear = f.seat == Seat::kFoot && knifereact::FoeNear(kFoeNear);
    float rib[3] = {};
    f.mirrored = hands::KnifeHipMiddle(rib) && rib[0] > 0.0f;
    f.knife = hands::KnifeHand() >= 0;
    f.grips = hands::FreeAwake();
    const recoilguns::Row* row = ammo::RowInSlot(ammo::HandSlot());
    f.stowed = hands::GunStowed();
    f.gun = !f.knife && !f.stowed && row != nullptr;
    f.longGun = f.gun && f.grips && recoil::Long(row->kind) && !recoil::Launcher(row->kind);
    f.squeezed = f.gunHand >= 0 && f.grip[f.gunHand] > 0.5f;
    f.twoHands = hands::TwoHands();
    const handmag::Gun* held = skin::HeldMagGun();
    const bool pistol = rounds.held == Held::kPistol, rifle = skin::RifleInHand();
    f.magazine = f.gun && (pistol || rifle || (held && !held->belt));
    f.button = pistol || rifle || !held || held->button;
    f.magOut = f.magazine && (pistol ? !ammo::PistolMagIn() : skin::MagazineOut());
    f.bolt = held && held->bolt;
    f.spare = rounds.spare;
    f.rack = f.magazine && !f.magOut && rounds.loaded > 0 &&
             (pistol ? ammo::PistolDry() : held ? hands::HeldChamberEmpty() : reload::BoltBack() || reload::ChamberEmpty());
    f.freshHeld = pouch::Holding() || (g_fromBelly[0] && hands::HoldsSomething(0)) || (g_fromBelly[1] && hands::HoldsSomething(1));
    // (A count that went down with the trigger pulled, by no hand of the mod's, is a shot.)
    f.shot = g_shots.Step(f.now, static_cast<int>(rounds.held) * 16 + ammo::HandSlot(), rounds.loaded, ammo::CountWrites(), f.gunHand >= 0 ? f.pull[f.gunHand] : 0.0f);
    f.guns = g_kit.guns, f.knifeCarried = g_kit.knife, f.launcherCarried = g_kit.launcher;
    f.launcher = skin::LauncherInHand() || skin::At4Held() || skin::JavelinHeld() || skin::HeldAerial() != nullptr;
    f.m320Carried = ammo::M320Carried(), f.m320 = hands::M320Held();
    f.grenades = g_grenades, f.grenadeHeld = g_grenadeHeld >= 0;
    f.claymores = g_claymores, f.c4 = g_c4, f.chargeHeld = g_chargeHeld + 1;
    f.leftX = g_left.x, f.leftY = g_left.y, f.turnX = g_right.x, f.turnY = g_right.y;
    f.walk = std::sqrt(f.leftX * f.leftX + f.leftY * f.leftY);
    f.stance = (std::max)(0, input::StanceIndex()), f.ducked = headmove::CrouchWanted();
    f.floorGun = f.first && taught::Show(Sign::kFloorGun) && pickups::GameWouldTake() == 1;
    f.jumped = input::JumpDown(), f.sprints = input::SprintHeld() && input::StickWalks();
}

// Whether anything is left to teach where he is: looked at twice a second.
bool Left(double now, Seat seat, bool first) {
    static double s_at = -1.0;
    static Seat s_seat = Seat::kOther;
    static bool s_first = false, s_any = false;
    if (now - s_at < 0.5 && s_seat == seat && s_first == first)
        return s_any;
    s_at = now, s_seat = seat, s_first = first, s_any = false;
    LookAtKit(now);
    Carried has{g_grenades, g_claymores, g_c4, g_kit.launcher, ammo::M320Carried(), skin::HeldMagGun() && skin::HeldMagGun()->belt, ladder::AtOne()};
    has.bolt = skin::HeldMagGun() && skin::HeldMagGun()->bolt;
    for (const Tip& t : kTips)
        s_any |= t.seat == seat && (first || !t.first) && Could(t.sign, has) && Shows(t.sign);
    g_gunSign.store(first && taught::Show(Sign::kGunSign), std::memory_order_relaxed);
    g_shotgunSign.store(first && !g_kit.shotgun, std::memory_order_relaxed);
    return s_any;
}

int PictureOf(int row) {
    const Tip& t = kTips[row];
    const Said s = SaidOf(ControlOf(t, g_facts.button), g_facts.family, g_facts.gunHand, g_facts.mirrored);
    return *s.words ? tutorialdraw::Tip(s.icon, s.words, DeedOf(t, g_facts.longGun)) : -1;
}

void SayTip(const Tips& t) {
    static constexpr const char* kWhat[] = {"", "comes up", "done: taught", "not done in 8 s", "out of the way (a scene, a prompt, a fight, or its moment is over)",
                                            "done with no tip up: he knows it, taught"};
    const int row = TipOf(t.which);
    if (t.event == Event::kNone || row < 0)
        return;
    const char* more = t.event != Event::kMissed && t.event != Event::kCut ? "" : taught::Show(t.which) ? ": once more later" : " again: taught";
    if (t.event == Event::kCame) {
        const Said s = SaidOf(ControlOf(kTips[row], g_facts.button), g_facts.family, g_facts.gunHand, g_facts.mirrored);
        Log("Tips: \"%s\" comes up: [%s] %s (%s: %s)", taught::Name(t.which), s.words, DeedOf(kTips[row], g_facts.longGun), SeatName(g_facts.seat), kTips[row].when);
    } else {
        Log("Tips: \"%s\" %s%s", taught::Name(t.which), kWhat[static_cast<int>(t.event)], more);
    }
}

// This frame's places, by the first of its cameras.
void Place(const gripicon::Camera& c) {
    Placing& p = g_place;
    if (p.done)
        return;
    p.done = true;
    const double now = Now(), dt = std::clamp(now - p.at, 0.0, 0.1);
    if (now - p.at > 0.5)  // (nothing was up)
        p.turned = false, p.tip = -1;
    p.at = now;
    const Drawn& d = g_drawn;
    // The room's way to the world's: the same head in both, evened out (the hands' frame and the picture's are not always the same one).
    if (std::fabs(d.back[1]) < 0.95f && std::fabs(c.rows[7]) < 0.95f) {
        const float turn = TurnBetween(d.back, c.rows + 6), apart = Wrapped(turn - p.turn);
        p.turn = !p.turned || std::fabs(apart) > 0.12f ? turn : p.turn + apart * 0.2f;
        p.turned = true;
    }
    g_count = 0;
    const auto overLid = [&](float* off) {
        if (d.lid && p.turned)
            Turned(d.lidOff, p.turn, off);
        return d.lid && p.turned;
    };
    const auto overHand = [&](int hand, float* off) {
        if (hand < 0 || !d.hand[hand] || !p.turned)
            return false;
        Turned(d.off[hand], p.turn, off);
        off[1] += kOverHand;
        return true;
    };
    float off[3];
    if (d.tip.tip >= 0 && d.tipPicture >= 0) {
        const int hand = d.at == At::kFront || d.at == At::kLid || d.gunHand < 0 ? -1 : d.at == At::kGunHand ? d.gunHand : 1 - d.gunHand;
        const bool fresh = p.tip != d.tip.tip, have = d.at == At::kLid ? overLid(off) : overHand(hand, off);
        if (fresh)
            p.tip = d.tip.tip, p.byHand = have && (d.at == At::kLid || InSight(c, off));  // (the lid's by the gun, brought into the view's edge if he looks elsewhere)
        if (!p.byHand)
            p.tipAt.Front(c, d.gunHand == 0 ? 1.0f : -1.0f, dt, fresh);
        else if (have)
            IntoSight(c, off), p.tipAt.Go(off, dt, fresh, 0.06f);
        tutorialdraw::Item& i = g_items[g_count];
        i = {};
        i.picture = d.tipPicture, i.alpha = d.tip.alpha, i.lit = d.tip.lit, i.bright = d.tip.bright;
        g_isTip[g_count++] = true;
    } else {
        p.tip = -1;
    }
    if (d.wordAlpha > 0.0f && d.wordPicture >= 0) {
        const bool fresh = p.wordOf != g_empties.at;
        p.wordOf = g_empties.at;
        if (overHand(d.wordHand >= 0 ? d.wordHand : d.gunHand >= 0 ? d.gunHand : 1, off))
            IntoSight(c, off), p.wordAt.Go(off, dt, fresh, 0.04f);
        else if (fresh)
            p.wordAt.Front(c, 0.0f, dt, true);
        tutorialdraw::Item& i = g_items[g_count];
        i = {};
        i.picture = d.wordPicture, i.alpha = d.wordAlpha, i.hands = 0.0f;  // (by the hand that tried: over it, never cut by it)
        g_isTip[g_count++] = false;
    }
}

void PlaceEye(int eye, const gripicon::Camera& c) {
    Place(c);
    for (int i = 0; i < g_count; ++i) {
        tutorialdraw::Item& item = g_items[i];
        float box[4];
        const gripicon::Placed p = g_isTip[i] ? PlaceOff(c, g_place.tipAt.off, kTipDegrees, 2.0f * gripicon::kRingUnits) : PlaceOff(c, g_place.wordAt.off, kWordDegrees, 53.0f);
        item.in[eye] = p.ok && tutorialdraw::Box(item.picture, box) && gripicon::Corners(c, eye, p, box, item.corners[eye]);
    }
    g_place.eye[eye] = true;
}

// What a frame of all this takes the processor, said once for each kind: with nothing to teach, and with something left (and nothing up).
struct Took {
    const char* what;
    double sum = 0.0;
    int frames = 0;
} g_took[2] = {{"nothing left to teach here"}, {"something left to teach, nothing up"}};
struct Timer {
    double from;
    Took& idle;
    ~Timer() {
        if (g_drawn.on)
            return;
        Took& t = tutorialrun::Teaching() ? g_took[1] : idle;
        constexpr int kFrames = 2000;
        if (t.frames >= kFrames)
            return;
        t.sum += Now() - from;
        if (++t.frames == kFrames)
            Log("Tips: a frame with %s takes the processor %.2f us (%d frames)", t.what, t.sum / kFrames * 1e6, kFrames);
    }
};

}  // namespace

namespace tutorialrun {

void ReadWords(char* text) {
    bool words = true, log = false, first = false;
    static char s_test[32] = "";
    char test[32] = "";
    int pouch = 0;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t length = end ? static_cast<size_t>(end - line) : std::strlen(line);
        char one[96] = "";
        std::memcpy(one, line, (std::min)(length, sizeof(one) - 1));
        const char* at = one;
        while (*at == ' ' || *at == '\t')
            ++at;
        const auto starts = [&](const char* word) { return weaponwords::WordAt(at, word) == at; };
        int v = 0;
        bool mine = true;
        if (starts("nowords"))
            words = sscanf_s(at + 7, "%d", &v) != 1 || v != 0;
        else if (starts("tiplog"))
            log = sscanf_s(at + 6, "%d", &v) == 1 && v != 0;
        else if (starts("tipfirst"))
            first = sscanf_s(at + 8, "%d", &v) == 1 && v != 0;
        else if (starts("pouchempty"))
            pouch = sscanf_s(at + 10, "%d", &v) == 1 ? v : 1;
        else if (starts("tiptest"))
            sscanf_s(at + 7, "%31s", test, static_cast<unsigned>(sizeof(test)));
        else
            mine = false;
        if (mine)
            std::memset(line, ' ', length && line[length - 1] == '\r' ? length - 1 : length);
        line = end ? end + 1 : nullptr;
    }
    static bool s_said = false;
    if (!s_said || words != g_words.load(std::memory_order_relaxed))
        Log("No words: NO AMMO, NO GRENADES, NO C4, NO CLAYMORES %s", words ? "on (weapon.txt nowords 1, the default): 1.2 s as a try finds nothing left" : "off (weapon.txt nowords 0)");
    s_said = true;
    g_words.store(words, std::memory_order_relaxed);
    g_log.store(log, std::memory_order_relaxed);
    g_anyFirst.store(first, std::memory_order_relaxed);
    static int s_pouch = 0;
    if (pouch != s_pouch) {
        s_pouch = pouch;
        if (pouch)
            ammo::Refill(0);
    }
    if (std::strcmp(test, s_test) != 0) {
        strcpy_s(s_test, test);
        g_testTip = g_testWord = -1;
        static constexpr const char* kWords[] = {"no_ammo", "no_grenades", "no_c4", "no_claymores"};
        for (int i = 0; i < kTipCount; ++i)
            if (_stricmp(test, taught::Name(kTips[i].sign)) == 0)
                g_testTip = i;
        for (int i = 0; i < 4 && g_testTip < 0; ++i)
            if (_stricmp(test, kWords[i]) == 0)
                g_testWord = i;
        if (*test)
            Log("Tips: weapon.txt tiptest %s: %s", test, g_testTip >= 0 || g_testWord >= 0 ? "shown once, now" : "no tip or word of that name");
    }
    if (words || g_testTip >= 0 || taught::Mode() != 0) {
        tutorialdraw::Start();
        if (words)  // (made ahead: each is to be there as the gun clicks)
            for (int i = 0; i < static_cast<int>(Empty::kCount); ++i)
                tutorialdraw::Word(EmptyText(static_cast<Empty>(i)));
    }
}

void NoteSticks(XrVector2f left, XrVector2f right) { g_left = left, g_right = right; }
void NoteMenu() { g_menu.store(true, std::memory_order_relaxed); }
void NoteLauncherOpen() { g_launcherOpen = true; }
void NoteRecentered() { g_recentered.store(true, std::memory_order_relaxed); }
void NoteProfile(const char* path) {
    if (Family f; controlwords::FamilyOf(path, f))
        g_family.store(static_cast<int>(f), std::memory_order_relaxed);
}
void NoteClick(bool grenadeLauncher) { (grenadeLauncher ? g_clickedM320 : g_clicked).store(true, std::memory_order_relaxed); }
void NoteGrenades(int count, int noneBy, int holding) {
    g_grenades = count, g_grenadeHeld = holding;
    if (noneBy >= 0)
        g_noGrenade.store(noneBy, std::memory_order_relaxed);
}
void NoteCharges(int claymores, int c4, int held, bool holding) { g_claymores = claymores, g_c4 = c4, g_chargeHeld = held, g_charge = holding; }
bool SignOverGun() { return g_gunSign.load(std::memory_order_relaxed); }
bool KeepsSign(const char* name) { return g_shotgunSign.load(std::memory_order_relaxed) && Named(name, kAwaited); }
bool Also(bool ring) {
    g_ring.store(ring, std::memory_order_relaxed);
    return ring || Up();
}

void Step(const XrPosef& head) {
    const double now = Now();
    Facts& f = g_facts;
    f.now = now;
    // (Taken every frame, wanted or not: none is left over for a later one.)
    f.click = g_clicked.exchange(false, std::memory_order_relaxed);
    bool clickM320 = g_clickedM320.exchange(false, std::memory_order_relaxed);
    f.recentered = g_recentered.exchange(false, std::memory_order_relaxed);
    f.menu = g_menu.exchange(false, std::memory_order_relaxed);
    int noGrenade = g_noGrenade.exchange(-1, std::memory_order_relaxed);
    const bool launcherOpen = std::exchange(g_launcherOpen, false);
    if (now - g_stepAt > kGap)
        f.click = clickM320 = false, noGrenade = -1;  // (from before the headset was off, or a loading: no try of now)
    g_stepAt = now;

    const bool tips = taught::Mode() != 0, words = g_words.load(std::memory_order_relaxed);
    const bool testing = g_testTip >= 0 || g_testWord >= 0;
    if (!tips && !words && !testing) {
        g_drawn.on = false;
        g_up.store(false, std::memory_order_relaxed);
        g_gunSign.store(false, std::memory_order_relaxed);
        g_shotgunSign.store(false, std::memory_order_relaxed);
        g_teaching.store(false, std::memory_order_relaxed);
        return;
    }
    if (const unsigned life = ammo::LifeSerial(); life != g_kit.life) {
        g_kit = Kit{}, g_kit.life = life;
        g_level = Level{}, g_level.lookAt = now + 2.0;
        g_shots.Forget();
    }
    const Timer timed{now, g_took[0]};
    f.seat = SeatNow();
    bool teach = false;
    if (tips) {
        LookForLevel(now);
        f.first = g_level.first || g_anyFirst.load(std::memory_order_relaxed);
        teach = Left(now, f.seat, f.first) || g_tips.Current() >= 0;
    } else {
        g_gunSign.store(false, std::memory_order_relaxed), g_shotgunSign.store(false, std::memory_order_relaxed);  // ("tips 0": no sign that teaches either)
    }
    g_teaching.store(teach, std::memory_order_relaxed);
    // A gun taken up; the grips closed afresh, or not.
    const uint32_t swap = pickups::NewestSwap();
    f.tookGun = g_swapKnown && swap != g_swapWas;
    g_swapWas = swap, g_swapKnown = true;
    bool shut[2] = {}, any = f.click || clickM320 || noGrenade >= 0 || f.tookGun;
    for (int h = 0; h < 2; ++h) {
        const bool read = input::SqueezeRead(h);
        f.grip[h] = read ? input::Squeeze(h) : 0.0f;
        shut[h] = g_squeeze[h].Fresh(read, f.grip[h]);
        any |= shut[h];
        if (f.grip[h] < kOpenGrip)
            g_fromBelly[h] = false;
    }
    g_kit.hadC4 |= g_c4 > 0, g_kit.hadClaymores |= g_claymores > 0;
    Drawn& d = g_drawn;
    if (!teach && !any && !testing && !(g_empties.Alpha(now) > 0.0f)) {  // (nothing to teach, nothing tried: over here, as nearly every frame is)
        g_wasEmpty[0] = hands::HandEmpty(0), g_wasEmpty[1] = hands::HandEmpty(1);
        d.on = false;
        g_up.store(false, std::memory_order_relaxed);
        return;
    }
    f.family = static_cast<Family>(g_family.load(std::memory_order_relaxed));
    f.pull[0] = input::Trigger(0), f.pull[1] = input::Trigger(1);
    const char* const why = WhyNot(f.seat);
    f.play = !*why;
    f.card = cardrun::Up();
    const char* const none = *why || !f.card ? why : "a picture of his controller is up";
    static const char* s_why = nullptr;
    if (g_log.load(std::memory_order_relaxed) && teach && none != s_why)
        s_why = none, Log("Tips: %s%s (%s)", *none ? "none may show: " : "may show", none, SeatName(f.seat));

    // Where the hands are off the neck, in the body's axes (pouch.h: right (cos, 0, -sin), forward (-sin, 0, -cos)): the belly, the right chest.
    float neck[3], yaw = 0.0f;
    const bool body = pouch::BodyFrame(neck, yaw);
    const float cs = std::cos(yaw), sn = std::sin(yaw);
    const XrQuaternionf& q = head.orientation;
    // The machine gun's cover: from the head's own axes into the room's.
    const lidsign::Seen lid = beltguns::TakeLid();
    f.lidAsk = g_lidAsk.Step(now, lid), f.lidUp = lid.up;
    if (d.lid = lid.belt; d.lid) {
        const float v[3] = {lid.at[0], lid.at[1], lid.at[2]}, u[3] = {q.x, q.y, q.z};
        const float t[3] = {2.0f * (u[1] * v[2] - u[2] * v[1]), 2.0f * (u[2] * v[0] - u[0] * v[2]), 2.0f * (u[0] * v[1] - u[1] * v[0])};
        d.lidOff[0] = v[0] + q.w * t[0] + u[1] * t[2] - u[2] * t[1];
        d.lidOff[1] = v[1] + q.w * t[1] + u[2] * t[0] - u[0] * t[2];
        d.lidOff[2] = v[2] + q.w * t[2] + u[0] * t[1] - u[1] * t[0];
    }
    f.tookLadder = ladder::HandTook();
    if (float at[3]; !f.lidAsk && (f.ladder = ladder::SignAt(at)))
        d.lid = true, std::memcpy(d.lidOff, at, sizeof(at));  // (the ladder's sign: on it, in the lid's way)
    d.back[0] = 2.0f * (q.x * q.z + q.w * q.y), d.back[1] = 2.0f * (q.y * q.z - q.w * q.x), d.back[2] = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
    EmptyIn e;
    for (int h = 0; h < 2; ++h) {
        XrPosef p;
        d.hand[h] = input::HandPose(h, p) || (h == 0 && input::StandInLeftPose(p));
        if (!d.hand[h])
            continue;
        d.off[h][0] = p.position.x - head.position.x, d.off[h][1] = p.position.y - head.position.y, d.off[h][2] = p.position.z - head.position.z;
        if (!body)
            continue;
        const float n[3] = {p.position.x - neck[0], p.position.y - neck[1], p.position.z - neck[2]};
        const float off[3] = {n[0] * cs - n[2] * sn, n[1], -n[0] * sn - n[2] * cs};
        e.belly[h] = ammozone::Inside(off), e.rightChest[h] = charge::AtChest(off);
        if (shut[h] && e.belly[h])
            g_fromBelly[h] = true;
    }

    const Rounds rounds = RoundsNow();
    f.gunHand = hands::HoldsGun() && hands::KnifeHand() < 0 ? hands::GripHand() : -1;
    f.hurt = false;
    if (teach || testing)
        Gather(rounds);

    // ---- the plain words ----
    if (words) {
        e.play = f.play && f.seat == Seat::kFoot;
        e.click = f.click || clickM320;
        e.loaded = clickM320 ? ammo::M320Loaded() : rounds.loaded, e.spare = clickM320 ? ammo::M320Spare() : rounds.spare;
        e.freshHeld = pouch::Holding() || hands::HoldsSomething(0) || hands::HoldsSomething(1);
        e.gunHand = f.gunHand;
        e.noGrenade = noGrenade;
        e.launcherOpen = launcherOpen && ammo::M320Loaded() < 1, e.launcherSpare = ammo::M320Spare();
        e.charge = g_charge;
        e.c4 = g_c4, e.claymores = g_claymores, e.hadC4 = g_kit.hadC4, e.hadClaymores = g_kit.hadClaymores;
        for (int h = 0; h < 2; ++h)
            e.shut[h] = shut[h], e.empty[h] = g_wasEmpty[h];
        if (AskEmpty(e, g_empties, now)) {
            const bool launcher = clickM320 || (e.launcherOpen && g_empties.hand >= 0);
            Log("No words: %s (%s; %d in %s, %d left for it; grenades %d, C4 %d, claymores %d)", EmptyText(g_empties.what),
                g_empties.hand < 0 ? "a pull clicked" : g_empties.hand ? "the right hand closed on nothing" : "the left hand closed on nothing", launcher ? ammo::M320Loaded() : e.loaded,
                launcher ? "the grenade launcher" : "the gun", launcher ? e.launcherSpare : e.spare, g_grenades, g_c4, g_claymores);
        }
    }
    g_wasEmpty[0] = hands::HandEmpty(0), g_wasEmpty[1] = hands::HandEmpty(1);
    if (g_testWord >= 0 && tutorialdraw::Word(EmptyText(static_cast<Empty>(g_testWord))) >= 0) {
        g_empties.at = -1e9;
        g_empties.Ask(static_cast<Empty>(g_testWord), f.gunHand < 0 ? 0 : 1 - f.gunHand, now);
        g_testWord = -1;
    }

    // ---- the tips ----
    const auto ready = [](int row) { return PictureOf(row) >= 0; };
    d.tip = {};
    if (g_testTip >= 0) {  // (a test's: up for eight seconds, nothing written)
        static double s_from = -1.0;
        static int s_of = -1;
        if (s_of != g_testTip)
            s_of = g_testTip, s_from = -1.0;
        if (s_from < 0.0 && ready(g_testTip))
            s_from = now;
        if (s_from >= 0.0) {
            d.tip = {g_testTip, gripicon::Soft(gripicon::Share(now, s_from, kIn)) * (1.0f - gripicon::Share(now, s_from + kUp, kOut)),
                     0.72f + 0.28f * static_cast<float>(std::cos(6.283185307 * (now - s_from) / 1.4)), 0.0f};
            if (now - s_from > kUp + kOut)
                g_testTip = s_of = -1, d.tip = {};
        }
    } else if (teach) {
        d.tip = g_tips.Step(f, kBook, ready);
        SayTip(g_tips);
    }
    // A gun taken up: the sign over them has done its work.
    if (tips) {
        if (f.tookGun && f.first && f.play && taught::Show(Sign::kGunSign)) {
            taught::Done(Sign::kGunSign);
            Log("Tips: \"%s\" done: taught (he has taken up a gun: no sign over the next ones)", taught::Name(Sign::kGunSign));
        }
    }

    // ---- what is drawn ----
    d.gunHand = f.gunHand;
    if (d.tip.tip >= 0)
        d.tipPicture = PictureOf(d.tip.tip), d.at = kTips[d.tip.tip].at;
    d.wordAlpha = g_empties.Alpha(now), d.wordHand = g_empties.hand;
    d.wordPicture = d.wordAlpha > 0.0f ? tutorialdraw::Word(EmptyText(g_empties.what)) : -1;
    d.on = d.tip.tip >= 0 || d.wordAlpha > 0.0f;
    g_up.store(d.on, std::memory_order_relaxed);
}

void EyePicture(ID3D11DeviceContext* ctx, int picture, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane) {
    if (!g_drawn.on || picture < 0 || picture > 1)
        return;
    g_lastCamera = camera, g_haveCamera = true;
    PlaceEye(picture, camera);
    if (depth && g_count && farPlane > nearPlane && nearPlane > 0.0f) {
        const float k = farPlane / (farPlane - nearPlane);
        tutorialdraw::Mask(ctx, picture, g_items, g_count, depth, nearPlane * k, k);
    }
}

void Present(IDXGISwapChain* swap) {
    static bool s_made = false;
    if (g_drawn.on && Now() - g_stepAt > kGap)
        g_drawn.on = false, g_up.store(false, std::memory_order_relaxed);  // (the hands' step isn't run: the headset off. Nothing is left standing in the window)
    if (!g_drawn.on && s_made)
        return;
    ID3D11Device* device = nullptr;
    const char* why = nullptr;
    const bool ready = swap && SUCCEEDED(swap->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) && tutorialdraw::Ready(device, &why);
    if ((ready || why) && !s_made) {
        s_made = true;
        if (why)
            Log("Tips: not drawn: %s", why);
    }
    if (g_drawn.on && ready && g_haveCamera && overlay::EyePicturesSoFar() == 2 && !overlay::PictureBlurred()) {
        const double from = Now();
        for (int eye = 0; eye < 2; ++eye)
            if (!g_place.eye[eye])
                PlaceEye(eye, g_lastCamera);
        const int masks = tutorialdraw::Masks();
        ID3D11DeviceContext* ctx = nullptr;
        ID3D11Texture2D* window = nullptr;
        device->GetImmediateContext(&ctx);
        if (g_count && ctx && SUCCEEDED(swap->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&window))) && window) {
            tutorialdraw::Draw(ctx, window, g_items, g_count);
            static int s_masks = -1;
            if (s_masks != masks) {
                s_masks = masks;
                Log("Tips: drawn in both eyes, %s; the draw takes the processor %.0f us", masks == 2 ? "the player's hands kept over them" : "over the player's hands too (no depth read)",
                    (Now() - from) * 1e6);
            }
        }
        if (window)
            window->Release();
        if (ctx)
            ctx->Release();
    }
    if (device)
        device->Release();
    g_place.done = g_place.eye[0] = g_place.eye[1] = false;
    g_haveCamera = false;
    g_count = 0;
}

}  // namespace tutorialrun
