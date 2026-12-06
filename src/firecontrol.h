#pragma once
// Fire selectors as the real ones (#72's selector item; #85): each gun's selector (its kind, the order of its positions on the real gun, the hand
// that works it), the game's own modes (BF3: auto, a burst of 2 or 3, single; docs/research/weapons-catalog.md 4.1.10 and the gun sheets), the
// selector stepped one position at a time, the AUG's two-stage trigger, and what one pull fires. Engine-free: the hands map an input onto Step().
//   - A position the BF3 gun lacks is skipped; a mode the game gives that the real selector lacks (the G36C's 2-round burst) is the last position.
//   - Safe: real selectors have one; BF3 has no safe. Options::withSafe (off) adds it and then the trigger does nothing there (the owner decides).
//   - `checked` false: the real selector or the game's modes aren't in the catalog or the class issues yet (#73-#77, #79); the bench decides.
// Named by the menu's names, the same as src/gunfacts.h (#82).

#include <array>
#include <string_view>
#include <vector>

namespace firecontrol {

enum class Mode { kSafe, kSingle, kBurst, kAuto };

enum class Kind {
    kArLever,      // an AR's lever on the left, above the grip: the trigger hand's thumb (safe, semi, auto or burst)
    kAmbiLever,    // the same both sides (HK416, SCAR, G36, MP7, SIG 553 ...): the trigger hand's thumb
    kHkLever,      // HK's S-E-F lever on the left: the trigger hand's thumb
    kAkLever,      // the AK's big lever on the right (safe up, auto middle, semi down): the trigger hand's index finger or the support hand
    kGuardLever,   // in or ahead of the trigger guard (FAMAS, M14/M39, SKS, AS Val): the trigger finger
    kTriggerDisc,  // a disc or dial at the trigger (F2000, P90): the trigger finger
    kRearSelector, // behind the magazine on a bullpup's stock (SA80, QBZ-95, QBU-88): the support hand
    kProgressive,  // the AUG: no selector, the trigger's first stage single, past it auto (a crossbolt safe)
    kCrossbolt,    // a safety only (the belt-feds, the 870, the M1014): fire or safe
    kSlideLever,   // the G18's lever at the slide's rear left: the support hand's thumb
    kFrameLever,   // the 93R's lever on the frame: the trigger hand's thumb
    kNone,         // nothing to set: a turn bolt, a revolver, a pistol (its safety isn't a mode in BF3)
};

enum class Hand { kTriggerThumb, kTriggerFinger, kSupport, kNone };

inline Hand HandFor(Kind k) {
    switch (k) {
    case Kind::kArLever:
    case Kind::kAmbiLever:
    case Kind::kHkLever:
    case Kind::kFrameLever:
    case Kind::kCrossbolt: return Hand::kTriggerThumb;
    case Kind::kGuardLever:
    case Kind::kTriggerDisc:
    case Kind::kAkLever: return Hand::kTriggerFinger;  // (an AK's lever is also swept down by the support hand: either works it)
    case Kind::kRearSelector:
    case Kind::kSlideLever: return Hand::kSupport;
    default: return Hand::kNone;
    }
}

struct Gun {
    std::string_view name;
    Kind kind;
    std::string_view order;  // the real selector's positions in order: '-' safe, '1' single, 'B' burst, 'A' auto
    std::string_view modes;  // the game's modes, the default first: 'A' auto, '2' or '3' a burst of that many, 'S' single
    bool checked;
};

inline const std::vector<Gun>& All() {
    using K = Kind;
    static const std::vector<Gun> guns = {
        // ---- #73 assault rifles ----
        {"M16A3", K::kArLever, "-1A", "AS", false},   // the catalog: the campaign's M16A4 has "the multiplayer M16A3's modes", auto and single
        {"M416", K::kAmbiLever, "-1A", "AS", true},   // the catalog: auto and single (a 2011 patch removed burst)
        {"AEK-971", K::kAkLever, "-A1B", "A3S", false},  // modes: the catalog; the real one's selector is on the left (to see)
        {"M16A4", K::kArLever, "-1B", "3S", false},   // #73: burst and semi
        {"F2000", K::kTriggerDisc, "-1A", "AS", true},
        {"AN-94", K::kAkLever, "-1BA", "2AS", true},  // the 2-round burst the default (the catalog); a separate rotary selector on the real one
        {"G3A3", K::kHkLever, "-1A", "AS", true},
        {"KH2002", K::kAmbiLever, "-1B", "3S", false},  // modes: the catalog (burst the default, no auto); the real selector to see
        {"AK-74M", K::kAkLever, "-A1", "AS", true},
        {"FAMAS", K::kGuardLever, "-1A", "A3S", false},  // a burst selector of its own behind the magazine on the real one
        {"L85A2", K::kRearSelector, "-1A", "AS", false},
        {"SCAR-L", K::kAmbiLever, "-1A", "AS", false},
        {"AUG A3", K::kProgressive, "-1A", "AS", false},  // #73: half pull semi, full auto
        // ---- #74 carbines ----
        {"G36C", K::kAmbiLever, "-1A", "A2S", true},  // BF3's 2-round burst: the game's extra position
        {"AKS-74u", K::kAkLever, "-A1", "AS", true},
        {"M4A1", K::kArLever, "-1A", "AS", true},
        {"SG553", K::kAmbiLever, "-1BA", "A3S", true},  // the SIG 550's S, 1, 3, 20
        {"G53", K::kHkLever, "-1A", "AS", false},
        {"QBZ-95B", K::kRearSelector, "-1A", "AS", false},
        {"ACW-R", K::kAmbiLever, "-1A", "AS", false},
        {"MTAR-21", K::kAmbiLever, "-1A", "AS", false},
        {"SCAR-H", K::kAmbiLever, "-1A", "AS", true},
        {"M4", K::kArLever, "-1B", "3S", true},  // #74: burst and semi, starts in burst
        {"A-91", K::kAmbiLever, "-1A", "AS", false},
        // ---- #75 LMGs ----
        {"M249", K::kCrossbolt, "-A", "A", true},
        {"PKP Pecheneg", K::kCrossbolt, "-A", "A", true},
        {"M240B", K::kCrossbolt, "-A", "A", true},
        {"RPK-74M", K::kAkLever, "-A1", "AS", true},
        {"M60E4", K::kCrossbolt, "-A", "A", true},
        {"Type 88 LMG", K::kCrossbolt, "-A", "A", true},
        {"QBB-95", K::kRearSelector, "-1A", "AS", false},
        {"MG36", K::kAmbiLever, "-1A", "AS", false},
        {"L86A2", K::kRearSelector, "-1A", "AS", false},
        {"LSAT", K::kCrossbolt, "-A", "A", false},
        {"M27 IAR", K::kAmbiLever, "-1A", "AS", true},
        // ---- #76 sniper rifles ----
        {"SVD", K::kAkLever, "-1", "S", true},
        {"MK11 Mod 0", K::kArLever, "-1", "S", true},
        {"M40A5", K::kNone, "1", "S", true},
        {"QBU-88", K::kRearSelector, "-1", "S", false},
        {"L96", K::kNone, "1", "S", true},
        {"M417", K::kAmbiLever, "-1A", "S", false},  // the real one fires auto; BF3's semi only (to see)
        {"JNG-90", K::kNone, "1", "S", true},
        {"SV98", K::kNone, "1", "S", true},
        {"SKS", K::kGuardLever, "-1", "S", false},
        {"M98B", K::kNone, "1", "S", true},
        {"M39 EMR", K::kGuardLever, "-1", "S", true},
        // ---- #77 shotguns and PDWs ----
        {"M1014", K::kCrossbolt, "-1", "S", true},
        {"Saiga 12K", K::kAkLever, "-1", "S", false},
        {"870MCS", K::kCrossbolt, "-1", "S", true},
        {"DAO-12", K::kNone, "1", "S", true},
        {"USAS-12", K::kArLever, "-1A", "AS", true},
        {"MK3A1", K::kCrossbolt, "-A", "A", false},
        {"SPAS-12", K::kCrossbolt, "-1", "S", false},
        {"UMP-45", K::kHkLever, "-1A", "A2S", false},  // the catalog: auto, single and burst (its count to see)
        {"PP-2000", K::kAmbiLever, "-1A", "AS", true},
        {"PDW-R", K::kAmbiLever, "-1A", "A3S", false},  // the catalog: auto, single and burst (its count to see)
        {"P90", K::kTriggerDisc, "-1A", "AS", true},
        {"MP7", K::kAmbiLever, "-1A", "AS", true},
        {"AS VAL", K::kGuardLever, "-A1", "AS", false},
        {"PP-19", K::kAkLever, "-A1", "AS", false},
        {"M5K", K::kHkLever, "-1A", "AS", false},
        // ---- #79 sidearms ----
        {"M1911", K::kNone, "1", "S", true},
        {"M9", K::kNone, "1", "S", true},
        {"G17C", K::kNone, "1", "S", true},
        {"MP443", K::kNone, "1", "S", true},
        {"G18", K::kSlideLever, "1A", "AS", false},  // #79: full auto, the selector at the slide's rear left
        {".44 Magnum", K::kNone, "1", "S", true},
        {"93R", K::kFrameLever, "1B", "3S", false},
        {"MP412 Rex", K::kNone, "1", "S", true},
    };
    return guns;
}

inline const Gun* Find(std::string_view name) {
    for (const Gun& g : All())
        if (g.name == name)
            return &g;
    return nullptr;
}

// The burst's count (0: no burst).
inline int BurstCount(const Gun& g) {
    for (char c : g.modes)
        if (c == '2' || c == '3')
            return c - '0';
    return 0;
}
inline bool Has(const Gun& g, Mode m) {
    for (char c : g.modes)
        if ((m == Mode::kAuto && c == 'A') || (m == Mode::kSingle && c == 'S') || (m == Mode::kBurst && (c == '2' || c == '3')))
            return true;
    return false;
}
inline Mode DefaultMode(const Gun& g) {
    const char c = g.modes.empty() ? 'S' : g.modes[0];
    return c == 'A' ? Mode::kAuto : c == 'S' ? Mode::kSingle : Mode::kBurst;
}

struct Options {
    bool withSafe = false;  // a safe position (BF3 has none): the owner decides
};

// The positions the hand steps through, in the real selector's order: the ones the game has, then the game's modes the real one lacks.
inline std::vector<Mode> Positions(const Gun& g, const Options& o = {}) {
    std::vector<Mode> p;
    const auto add = [&](Mode m) {
        for (Mode x : p)
            if (x == m)
                return;
        p.push_back(m);
    };
    for (char c : g.order) {
        if (c == '-' && o.withSafe)
            add(Mode::kSafe);
        else if (c == '1' && Has(g, Mode::kSingle))
            add(Mode::kSingle);
        else if (c == 'A' && Has(g, Mode::kAuto))
            add(Mode::kAuto);
        else if (c == 'B' && Has(g, Mode::kBurst))
            add(Mode::kBurst);
    }
    for (Mode m : {Mode::kSingle, Mode::kBurst, Mode::kAuto})
        if (Has(g, m))
            add(m);  // the game's extra position
    return p;
}

// One gun's selector as the hand finds it: at the game's default mode; stepped one position at a time, stopping at the ends as a lever does.
class Selector {
public:
    explicit Selector(const Gun& g, const Options& o = {}) : gun_(&g), positions_(firecontrol::Positions(g, o)) {
        for (size_t i = 0; i < positions_.size(); ++i)
            if (positions_[i] == DefaultMode(g))
                at_ = i;
    }
    // +1 towards the end of the real order (an AR's lever forward, an AK's down), -1 back. False when it was already at that end, or the gun
    // has nothing to set (the AUG: the trigger sets it).
    bool Step(int direction) {
        if (gun_->kind == Kind::kProgressive || gun_->kind == Kind::kNone || positions_.size() < 2)
            return false;
        if (direction > 0 && at_ + 1 < positions_.size())
            return ++at_, true;
        if (direction < 0 && at_ > 0)
            return --at_, true;
        return false;
    }
    Mode Current() const { return positions_.empty() ? Mode::kSingle : positions_[at_]; }
    // The mode one pull fires, the trigger pulled to `fraction` (0-1): the AUG's first stage single, past kProgressiveAuto auto.
    Mode Firing(double fraction) const {
        if (gun_->kind == Kind::kProgressive && Current() != Mode::kSafe)
            return fraction >= kProgressiveAuto && Has(*gun_, Mode::kAuto) ? Mode::kAuto : Mode::kSingle;
        return Current();
    }
    const std::vector<Mode>& Positions() const { return positions_; }
    static constexpr double kProgressiveAuto = 0.8;  // the AUG's second stage (tuning)

private:
    const Gun* gun_;
    std::vector<Mode> positions_;
    size_t at_ = 0;
};

// What one pull fires in a mode: 0 safe, 1 single, the burst's count, -1 auto (as long as it is held).
inline int ShotsPerPull(const Gun& g, Mode m) {
    switch (m) {
    case Mode::kSafe: return 0;
    case Mode::kSingle: return 1;
    case Mode::kBurst: return BurstCount(g);
    case Mode::kAuto: return -1;
    }
    return 1;
}

}  // namespace firecontrol
