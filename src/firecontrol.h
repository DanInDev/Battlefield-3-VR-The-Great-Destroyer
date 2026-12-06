#pragma once
// Fire selectors as the real ones (#72's selector item; #85): each gun's selector (its kind, the order of its positions on the real gun, the hand
// that works it), the game's own modes (BF3: auto, a burst of 2 or 3, single; docs/research/weapons-catalog.md 4.1.10 and the gun sheets), the
// selector stepped one position at a time, the AUG's two-stage trigger, and what one pull fires. Engine-free: the hands map an input onto Step().
//   - A position the BF3 gun lacks is skipped; a mode the game gives that the real selector lacks (the G36C's 2-round burst) is the last position.
//   - Safe: real selectors have one; BF3 has no safe. Options::withSafe (off) adds it and then the trigger does nothing there (the owner decides).
//   - Two flags per row: `modesSourced` (the game's modes) and `selectorSourced` (the real selector's kind) from the catalog or the class issues
//     (#73-#77, #79); false: a guess for the bench or the real gun's manual to settle.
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
    bool modesSourced;       // the game's modes from the catalog (4.1.10, the gun sheets) or the class issues
    bool selectorSourced;    // the real selector's kind from the catalog or the class issues (the order where they give it); or nothing to set
};

inline const std::vector<Gun>& All() {
    using K = Kind;
    static const std::vector<Gun> guns = {
        // ---- #73 assault rifles ----
        {"M16A3", K::kArLever, "-1A", "AS", false, true},   // the catalog: the campaign's M16A4 has "the multiplayer M16A3's modes", auto and single
        {"M416", K::kAmbiLever, "-1A", "AS", true, true},   // the catalog: auto and single (a 2011 patch removed burst)
        {"AEK-971", K::kAkLever, "-A1B", "A3S", true, false},  // modes: the catalog; the real one's selector is on the left (to see)
        {"M16A4", K::kArLever, "-1B", "3S", true, true},   // #73: burst and semi
        {"F2000", K::kTriggerDisc, "-1A", "AS", true, true},
        {"AN-94", K::kArLever, "-1BA", "2AS", true, true},  // the catalog: a crossbolt safe at the guard, a separate selector at the left rear (its order to see)
        {"G3A3", K::kHkLever, "-1A", "AS", true, true},
        {"KH2002", K::kRearSelector, "-1B", "3S", true, true},  // the catalog: burst the default, no auto; the selector at the rear left
        {"AK-74M", K::kAkLever, "-A1", "AS", true, true},
        {"FAMAS", K::kGuardLever, "-1A", "A3S", false, false},  // a burst selector of its own behind the magazine on the real one
        {"L85A2", K::kRearSelector, "-1A", "AS", false, false},
        {"SCAR-L", K::kAmbiLever, "-1A", "AS", false, false},
        {"AUG A3", K::kProgressive, "-1A", "AS", true, true},  // #73: half pull semi, full auto
        // ---- #74 carbines ----
        {"G36C", K::kAmbiLever, "-1A", "A2S", true, false},  // BF3's 2-round burst: the game's extra position
        {"AKS-74u", K::kAkLever, "-A1", "AS", true, true},
        {"M4A1", K::kArLever, "-1A", "AS", true, true},
        {"SG553", K::kAmbiLever, "-1BA", "A3S", true, false},  // the SIG 550's S, 1, 3, 20
        {"G53", K::kHkLever, "-1A", "AS", false, false},
        {"QBZ-95B", K::kRearSelector, "-1A", "AS", false, false},
        {"ACW-R", K::kAmbiLever, "-1A", "AS", false, false},
        {"MTAR-21", K::kAmbiLever, "-1A", "AS", false, false},
        {"SCAR-H", K::kAmbiLever, "-1A", "AS", true, true},
        {"M4", K::kArLever, "-1B", "3S", true, true},  // #74: burst and semi, starts in burst
        {"A-91", K::kAmbiLever, "-1A", "AS", false, false},
        // ---- #75 LMGs ----
        {"M249", K::kCrossbolt, "-A", "A", true, false},
        {"PKP Pecheneg", K::kCrossbolt, "-A", "A", true, false},
        {"M240B", K::kCrossbolt, "-A", "A", true, false},
        {"RPK-74M", K::kAkLever, "-A1", "AS", true, true},
        {"M60E4", K::kCrossbolt, "-A", "A", true, false},
        {"Type 88 LMG", K::kCrossbolt, "-A", "A", true, false},
        {"QBB-95", K::kRearSelector, "-1A", "AS", false, false},
        {"MG36", K::kAmbiLever, "-1A", "AS", false, false},
        {"L86A2", K::kRearSelector, "-1A", "AS", false, false},
        {"LSAT", K::kCrossbolt, "-A", "A", false, false},
        {"M27 IAR", K::kAmbiLever, "-1A", "AS", true, true},
        // ---- #76 sniper rifles ----
        {"SVD", K::kAkLever, "-1", "S", true, false},
        {"MK11 Mod 0", K::kArLever, "-1", "S", true, true},
        {"M40A5", K::kNone, "1", "S", true, true},
        {"QBU-88", K::kRearSelector, "-1", "S", false, false},
        {"L96", K::kNone, "1", "S", true, true},
        {"M417", K::kAmbiLever, "-1A", "S", false, false},  // the real one fires auto; BF3's semi only (to see)
        {"JNG-90", K::kNone, "1", "S", true, true},
        {"SV98", K::kNone, "1", "S", true, true},
        {"SKS", K::kGuardLever, "-1", "S", false, false},
        {"M98B", K::kNone, "1", "S", true, true},
        {"M39 EMR", K::kGuardLever, "-1", "S", true, false},
        // ---- #77 shotguns and PDWs ----
        {"M1014", K::kCrossbolt, "-1", "S", true, false},
        {"Saiga 12K", K::kAkLever, "-1", "S", true, false},
        {"870MCS", K::kCrossbolt, "-1", "S", true, false},
        {"DAO-12", K::kNone, "1", "S", true, true},
        {"USAS-12", K::kArLever, "-1A", "AS", true, false},
        {"MK3A1", K::kCrossbolt, "-A", "A", false, false},
        {"SPAS-12", K::kCrossbolt, "-1", "S", false, false},
        {"UMP-45", K::kHkLever, "-1A", "A2S", false, false},  // the catalog: auto, single and burst (its count to see)
        {"PP-2000", K::kAmbiLever, "-1A", "AS", true, false},
        {"PDW-R", K::kAmbiLever, "-1A", "A3S", false, false},  // the catalog: auto, single and burst (its count to see)
        {"P90", K::kTriggerDisc, "-1A", "AS", true, true},
        {"MP7", K::kAmbiLever, "-1A", "AS", true, false},
        {"AS VAL", K::kGuardLever, "-A1", "AS", true, true},
        {"PP-19", K::kAkLever, "-A1", "AS", false, false},
        {"M5K", K::kHkLever, "-1A", "AS", false, false},
        // ---- #79 sidearms ----
        {"M1911", K::kNone, "1", "S", true, true},
        {"M9", K::kNone, "1", "S", true, true},
        {"G17C", K::kNone, "1", "S", true, true},
        {"MP443", K::kNone, "1", "S", true, true},
        {"G18", K::kSlideLever, "1A", "AS", false, true},  // #79: full auto, the selector at the slide's rear left
        {".44 Magnum", K::kNone, "1", "S", true, true},
        {"93R", K::kFrameLever, "1B", "3S", false, false},
        {"MP412 Rex", K::kNone, "1", "S", true, true},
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
