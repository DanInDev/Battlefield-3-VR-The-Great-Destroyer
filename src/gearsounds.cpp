#include "gearsounds.h"

#include <windows.h>

#include <cmath>
#include <cstdio>

#include "aim.h"
#include "ammo.h"
#include "god.h"
#include "hands.h"
#include "input.h"
#include "leverfeelrun.h"
#include "log.h"
#include "mountseat.h"
#include "overlay.h"
#include "pouch.h"
#include "recoilrun.h"
#include "reload.h"
#include "skin.h"
#include "soundmake.h"
#include "sounds.h"
#include "trainpistol.h"
#include "tutorial_run.h"
#include "vanknockrun.h"

namespace {

gearrules::Words g_words;
gearrules::Gear g_gear;
uint32_t g_seed = 0;
gearrules::OwnSound g_own;
bool g_handleHeld = false;
float g_handleMost = 0.0f;
bool g_pistolFresh = false;  // the pistol's last pull on an empty chamber had fired nothing yet

double Seconds() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

// In play on foot: nothing scripted, no fight or key of a quick-time event, no seat of a vehicle's or a gun's, the level's two pictures drawn (no film, no
// loading screen), the soldier there, the game not paused. "" or why not.
const char* WhyNotInPlay() {
    if (input::InCutscene() || aim::Scripted() || vanknock::InScene())
        return "a scripted moment";
    if (input::QteFightLive() || input::QteKeyInPlay())
        return "a quick-time event";
    if (input::OnFoot() == 0 || mountseat::Seated() || mountseat::InVehicle() || mountseat::Jet() != jetseat::Kind::kNone)
        return "a seat";
    if (!god::PlayerClientSoldier() || overlay::LastFramePictures() < 2)
        return "no soldier, a film or a loading screen";
    if (skin::GamePaused() || overlay::LastFrameBlurred())  // (the gun and hands stood still; or, with no gun drawn, the menu's blur)
        return "the game is paused";
    return "";
}

// Small differences from one play to the next, so it's never the same click twice.
void Play(const char* name, float db, float volume, float pan = 0.0f, float pitch = 1.0f) {
    sounds::PlayAt(name, pan, gearrules::Amplitude(db) * volume, pitch);
}

void Dry(const char* why) {
    leverrun::Tap(why);  // (felt with it, by its own word)
    tutorialrun::NoteClick();
    if (!g_words.dry)
        return;
    const float db = gearrules::kDryDb + gearrules::Within(g_seed, -1.0f, 1.0f), pitch = gearrules::Within(g_seed, 0.97f, 1.03f);
    Play("dry", db, g_words.dryVolume, 0.0f, pitch);
    Log("Gear sounds: the dry click (%s; %.1f dB, volume %.2f)%s", why, db, g_words.dryVolume, sounds::Have("dry") ? "" : ": dry.wav isn't there, nothing heard");
}

// Its gun's own bolt home, softly: "lever_home" where the gun's "bolt" has its release's slap before it.
void ShortClack(float drawn, bool chambers, bool caught, const char* shape) {
    const float db = gearrules::ShortClackDb(drawn, chambers, caught);
    if (!g_words.lever || !std::isfinite(db))
        return;
    char name[48];
    sprintf_s(name, "lever_home_%s", shape ? shape : "");
    if (!shape || !sounds::Have(name))
        sprintf_s(name, "bolt_%s", shape ? shape : "");
    if (!shape || !sounds::Have(name))
        sprintf_s(name, "bolt");
    if (const char* own = trainpistol::Clip(shape, "bolt"))  // (the train's M9 as a held gun: its rig's own)
        sprintf_s(name, "%s", own);
    Play(name, db, 1.0f, 0.0f, gearrules::Within(g_seed, 0.98f, 1.02f));  // (leversound's own volume goes on every bolt's clip: sounds.cpp)
    Log("Gear sounds: the charging handle let go %.0f mm back, short of chambering: %s at %.1f dB", drawn * 1000.0f, name, db);
}

}  // namespace

namespace gearsounds {

const char* NotInPlay() {
    return WhyNotInPlay();
}

void SetWords(const gearrules::Words& words) {
    sounds::SetLeverGain(words.lever ? words.leverVolume : 1.0f);
    sounds::SetDryGain(gearrules::DryGain(words));
    overlay::WatchBlur(words.dry || words.gear || words.lever);
    if (words == g_words)
        return;
    if (words.gear != g_words.gear)
        g_gear = gearrules::Gear{}, g_gear.seed = GetTickCount();
    if (!g_seed)
        g_seed = GetTickCount() | 1u;
    g_words = words;
    char missing[96] = "";
    for (const char* name : {words.dry ? "dry" : "", words.gear ? "rustle_v0" : "", words.gear ? "sleeve_v0" : "", words.gear ? "aim_v0" : "",
                             words.lever ? "mag_touch_an94" : ""})
        if (*name && !sounds::Have(name))
            strcat_s(missing, *missing ? ", " : "; not made yet: "), strcat_s(missing, name);
    Log("Gear sounds: the dry click %s (volume %.2f), the gear's rustle %s (%.2f), the charging handle's %s (%.2f)%s%s", words.dry ? "on" : "off", words.dryVolume,
        words.gear ? "on" : "off", words.gearVolume, words.lever ? "on" : "off", words.leverVolume, words.log ? ", each said (gearlog 1)" : "", missing);
}

void Frame() {
    if (soundmake::PartsMaking())  // (in a start's first seconds: the clips of the gun in the hands made first)
        soundmake::HeldGun(skin::HeldShape());
    if (!g_words.gear && !g_words.lever)
        return;
    const double now = Seconds();
    if (g_words.lever) {
        // The M416's handle (reload.cpp chambers past its own mark, and its bolt sounds then unless it stays caught back): its longest draw watched, told
        // as it's let go.
        if (reload::HandleHeld()) {
            g_handleMost = g_handleHeld ? std::fmax(g_handleMost, reload::HandleBack()) : 0.0f;
            g_handleHeld = true;
        } else if (g_handleHeld) {
            g_handleHeld = false;
            if (!*NotInPlay())
                ShortClack(g_handleMost, g_handleMost >= gearrules::kM416ToCharge, reload::BoltBack(), "m416");
        }
    }
    if (!g_words.gear)
        return;
    gearrules::GearIn in;
    in.now = now;
    in.allowed = !*NotInPlay() && hands::On();
    in.ownSound = g_own.Heard(now, input::StickWalks(), input::StanceIndex(), input::JumpDown());
    in.sprint = input::SprintHeld();
    in.ownClip = sounds::SincePlay() < 400;
    if (in.allowed) {
        in.body = pouch::BodyFrame(in.neck, in.yaw);
        const float c = std::cos(in.yaw), s = std::sin(in.yaw);
        for (int side = 0; side < 2 && in.body; ++side) {
            XrPosef p;
            if (!input::HandPose(side, p))
                continue;
            // (The room into the body's axes, pouch.h: forward (-sin, 0, -cos), right (cos, 0, -sin).)
            const float d[3] = {p.position.x - in.neck[0], p.position.y - in.neck[1], p.position.z - in.neck[2]};
            gearrules::HandIn& h = in.hand[side];
            h.tracked = true;
            h.empty = hands::HandEmpty(side);
            h.at[0] = d[0] * c - d[2] * s, h.at[1] = d[1], h.at[2] = -d[0] * s - d[2] * c;
        }
        in.atEye = recoilrun::AtEye();
        static bool s_toldNoEye = false;
        if (recoilrun::On())
            s_toldNoEye = false;
        else if (!s_toldNoEye)
            s_toldNoEye = true, Log("Gear sounds: recoil is off (recoil.txt): the sights at the eye aren't known then, so no aiming sound; the rest as ever");
    }
    const gearrules::GearOut o = gearrules::Step(g_gear, in);
    if (o.what == gearrules::Rustle::kNone)
        return;
    const char* whose = o.hand < 0 ? "" : o.hand == 0 ? " the left hand" : " the right hand";
    if (*o.quiet) {
        if (g_words.log)
            Log("Gear sounds: %s%s%s%s: kept quiet, %s", gearrules::Word(o.what), *o.place ? " " : "", o.place, whose, o.quiet);
        return;
    }
    char name[32];
    sprintf_s(name, gearrules::Format(o.what), o.take);
    sounds::PlayAt(name, o.pan, gearrules::Amplitude(o.db) * g_words.gearVolume, o.pitch, true);
    if (g_words.log)
        Log("Gear sounds: %s%s%s%s: %s at %.1f dB, pitch %.2f", gearrules::Word(o.what), *o.place ? " " : "", o.place, whose, name, o.db, o.pitch);
}

void RefusedPull(bool fresh) {
    if (!g_words.dry && !leverrun::On())
        return;
    gearrules::DryIn in;
    in.allowed = !*NotInPlay();
    in.fresh = fresh;
    in.launcher = hands::LauncherEmpty() || hands::StingerEmpty() || hands::At4Spent();
    const bool held = skin::HeldByHand();
    in.gun = held || skin::RifleInHand();
    in.chamberEmpty = held ? hands::HeldChamberEmpty() : reload::ChamberEmpty();
    in.magazineOut = skin::MagazineOut();
    int loaded = 0, spare = 0;
    if (in.gun && ammo::Get(loaded, spare) && (held || ammo::MagazineSize() >= 5))  // (as FireBlocked: a gun loaded a round at a time isn't minded)
        in.loaded = loaded;
    if (leverfeel::RackLive() && in.magazineOut && in.loaded >= 0 && in.loaded <= 1)
        in.chamberEmpty = true;  // (weapon.txt "racklive": with the magazine out a round in the chamber would be counted over that one)
    if (gearrules::DryClick(in))
        Dry(in.launcher ? "the launcher has nothing to fire" : in.chamberEmpty ? "the chamber is empty" : "the magazine is empty");
    else if (g_words.log)
        Log("Gear sounds: no dry click: %s", !in.allowed ? NotInPlay() : !fresh ? "this pull fired the last round" : "the gun isn't empty (a round still chambered)");
}

void PistolPulled(bool fresh) {
    g_pistolFresh = fresh;
}

void PistolDryPull() {
    if ((g_words.dry || leverrun::On()) && g_pistolFresh && !*NotInPlay())
        Dry("the pistol's chamber is empty");
}

void LeverLet(float drawn, bool chambers, bool caught) {
    if (g_words.lever && !*NotInPlay())
        ShortClack(drawn, chambers, caught, skin::HeldShape());
}

bool MagazineTouched() {
    if (!g_words.lever)
        return false;
    const gearrules::Clip clip = gearrules::TouchClip(skin::HeldShape());
    static int s_last = -1;
    s_last = gearrules::Take(clip.takes, s_last, g_seed);
    char name[40];
    sprintf_s(name, clip.format, s_last);
    if (!sounds::Have(name))
        return false;
    Play(name, gearrules::kTouchDb, g_words.leverVolume);
    Log("Gear sounds: the magazine touched the old one: %s at %.1f dB", name, gearrules::kTouchDb);
    return true;
}

}  // namespace gearsounds
