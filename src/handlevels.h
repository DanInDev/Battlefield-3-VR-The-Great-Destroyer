#pragma once

// How loud the hands' sounds play, set by numbers (2026-12-22, the owner: "they barely had much gun sounds like cocking the lever back and stuff"). The
// cuts stand at one gain on the game's waves (tools/gamesounds.cpp kFinalGainDb), and in those a charging handle's pull is 10 dB and more under its own
// bolt's slam: the pull five guns share has its loudest 50 ms at -35.3 dB, under the noise of a battle in two recordings of the game (-36.6 dB its middle,
// -31.3 its loudest tenth, above 1 kHz). So each clip is measured as it's loaded and turned up, never down, till its loudest 50 ms stand where its kind's
// do, at most 12 dB, never past -4 dB at its peak, and never over the loudest moment of its own gun's reloads as the game has them (the UMP45's and the
// P90's are quiet guns; a borrowed sound: the gun it's lent to): a pull as loud as a bolt, a pouch's cloth under both. The files are never changed. What was set by ear (the body's cloth, the sights' sound, the landings) stays as it is.
//
// weapon.txt "handsounds <volume 0-3> [levelling 0/1]": how loud all of the mod's sounds play (1 without a line) and whether they're levelled so (1);
// "handsounds 1 0" is every sound as it was before. On top of it the game's own sound volume, as the player set it (GameGain). Pure: tools/handlevelstest.cpp.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

#include "soundwords.h"

namespace handlevels {

constexpr double kMostLiftDb = 12.0, kPeakDb = -4.0;
constexpr double kDryLiftDb = 7.5;  // the empty trigger's click, played 9.1 dB down (gearrules::kDryDb): its loudest 50 ms at about -27 instead of -34.5
constexpr double kSilenceDb = -120.0;
constexpr double kOverGunDb = 0.0;     // over the loudest 50 ms of its own gun's reloads (2.0 till the review of 2026-12-22: never louder than those)
constexpr double kNoCeiling = 1000.0;

struct Level {
    double loudest = kSilenceDb;  // dB of full scale: the loudest 50 ms' RMS
    double peak = kSilenceDb;
};
inline double Db(double amplitude) { return amplitude > 0.0 ? std::max(kSilenceDb, 20.0 * std::log10(amplitude)) : kSilenceDb; }
// Of one channel's 16-bit samples (a clip shorter than 50 ms: its energy over 50 ms, as it's heard).
inline Level Measure(const int16_t* pcm, size_t n, int rate = 48000) {
    const size_t window = static_cast<size_t>(std::max(1, rate / 20));
    int64_t sum = 0, best = 0;
    int peak = 0;
    for (size_t i = 0; pcm && i < n; ++i) {
        const int v = pcm[i];
        sum += static_cast<int64_t>(v) * v;
        if (i >= window)
            sum -= static_cast<int64_t>(pcm[i - window]) * pcm[i - window];
        best = std::max(best, sum);
        peak = std::max(peak, std::abs(v));
    }
    Level l;
    l.loudest = Db(std::sqrt(static_cast<double>(best) / static_cast<double>(window)) / 32768.0);
    l.peak = Db(peak / 32768.0);
    return l;
}

// Where a kind's loudest 50 ms stand (dB); NaN: that sound stays as it is. By the clip's part: "lever_an94" and "lever" are "lever".
inline double TargetDb(const char* name) {
    struct Kind {
        const char* part;
        double db;
    };
    static constexpr Kind kKinds[] = {
        // What a hand works with its whole strength: handles, bolts, a lid shut, the magazine home with the bolt's release.
        {"lever", -24.0}, {"lever_home", -24.0}, {"bolt", -24.0}, {"lid_shut", -24.0}, {"close", -24.0}, {"pistol_slide", -24.0}, {"mag_in_bolt", -24.0},
        // A pump and a bolt worked round by round: the loudest.
        {"pump_back", -22.0}, {"pump_fwd", -22.0}, {"bolt_up", -22.0}, {"bolt_back", -22.0}, {"bolt_fwd", -22.0}, {"bolt_down", -22.0},
        {"mag_in", -25.0}, {"pistol_mag_in", -25.0}, {"round_in", -25.0}, {"rocket_unlock", -25.0}, {"rocket_out", -25.0}, {"rocket_take", -25.0},
        {"rocket_catch", -25.0}, {"rocket_in", -25.0}, {"rocket_lock", -25.0},
        {"mag_out", -26.0}, {"pistol_mag_out", -26.0}, {"shell_in", -26.0}, {"port_in", -26.0}, {"open", -26.0}, {"open_latch", -26.0}, {"open_stop", -26.0},
        {"belt_lay", -26.0}, {"aerial_fold", -26.0}, {"aerial_take", -26.0}, {"aerial_open", -26.0}, {"aerial_fold_long", -26.0},
        {"notch", -27.0}, {"lid_up", -27.0}, {"take", -27.0},
        {"lid_latch", -28.0}, {"belt", -28.0},
        {"stow", -30.0}, {"stow_settle", -34.0},
    };
    const double none = std::numeric_limits<double>::quiet_NaN();
    if (!name)
        return none;
    if (!std::strncmp(name, "shell_land_v", 12))
        return -29.0;
    // (The longest part the name begins with, whole: "mag_in_bolt_mp7" isn't a "mag_in", "belt_lay_pkp" no "belt".)
    double target = none;
    size_t longest = 0;
    for (const Kind& k : kKinds)
        if (const size_t n = std::strlen(k.part); n > longest && !std::strncmp(name, k.part, n) && (!name[n] || name[n] == '_'))
            target = k.db, longest = n;
    return target;
}
inline bool IsDry(const char* name) { return name && !std::strncmp(name, "dry", 3) && (!name[3] || name[3] == '_'); }

// How much a clip is turned up: 0 to 12 dB. dryDown: the empty trigger's clicks are played turned down (weapon.txt "drysound", gearrules::DryGain).
// gunLoudest: the loudest 50 ms of its own gun's whole reloads, at the cuts' gain (soundmake::Loudest).
inline double LiftDb(const char* name, const Level& level, bool dryDown, double gunLoudest = kNoCeiling) {
    if (IsDry(name))
        return dryDown ? std::clamp(kPeakDb - level.peak, 0.0, kDryLiftDb) : 0.0;
    const double target = TargetDb(name);
    if (!std::isfinite(target) || level.loudest <= kSilenceDb)
        return 0.0;
    return std::clamp(std::min(std::min(target, gunLoudest + kOverGunDb) - level.loudest, kPeakDb - level.peak), 0.0, kMostLiftDb);
}
inline float Gain(double db) { return static_cast<float>(std::pow(10.0, db / 20.0)); }

struct Words {
    float volume = 1.0f;
    bool levelled = true;
    bool operator==(const Words& o) const { return volume == o.volume && levelled == o.levelled; }
};
constexpr float kMostVolume = 3.0f;
// weapon.txt's text (null: no file): the last "handsounds" line, its lines taken out. Anything that isn't a number: as without it.
inline Words ReadWords(char* text) {
    Words w;
    soundwords::Lines(text, "handsounds", true, [&](const char* rest) {
        w = Words{};
        float volume = 1.0f;
        int levelled = 1;
        const int n = sscanf_s(rest, "%f %d", &volume, &levelled);
        if (n >= 1 && std::isfinite(volume) && volume >= 0.0f)
            w.volume = std::min(volume, kMostVolume);
        if (n >= 2)
            w.levelled = levelled != 0;
    });
    return w;
}

// The game's own sound volume, "GstAudio.Volume <0-1>" in the player's settings file; -1: not in the text.
inline float GameVolume(const char* text, size_t size) {
    static constexpr char kKey[] = "GstAudio.Volume ";
    const std::string all(text ? text : "", text ? size : 0);
    const size_t at = all.find(kKey);
    if (at == std::string::npos || (at && all[at - 1] != '\n'))
        return -1.0f;
    const std::string rest = all.substr(at + sizeof(kKey) - 1, 24);
    float v = -1.0f;
    // (Cut off in the middle of the number: not read, the file is being written.)
    return rest.find_first_of("\r\n") != std::string::npos && sscanf_s(rest.c_str(), "%f", &v) == 1 && std::isfinite(v) && v >= 0.0f && v <= 1.0f ? v : -1.0f;
}

// What that volume does to the mod's sounds. How the game turns its number into loudness isn't measured yet (questions_soundsall.md, 2 f): straight, the
// mildest guess (0.25 is 12 dB down); a measured curve goes here. Not read (-1): as at 1.
inline float GameGain(float volume) { return volume >= 0.0f && volume <= 1.0f ? volume : 1.0f; }

}  // namespace handlevels
