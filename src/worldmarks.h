#pragma once

// The rest of the HUD put where it belongs (the owner, 2026-12-16, issue #100): with a hand at the brow the team and the spotted enemies get a mark over
// their heads; points won show for a moment beside the end of the barrel, partly behind it; a hit shows on the enemy where the bullet struck; a thing to
// use says so at the thing itself. The client Lua tells all of it (server/mods/bfvr-sync/ext/Client/worldmarks.lua), worldmarks.cpp draws it. This
// part is header only, no game calls, so tools/worldmarkstest.cpp runs it without the game.
//
// The lines (posebridge.cpp hands them here; '_' between fields and people, ',' within one, percent-encoded or not):
//   GET /people/<S|T|E>,<player id>,<x>,<y>,<z>_...   or /people/-     squad, team, a spotted enemy; the soldier's feet, world metres
//   GET /mark/hit/<x>_<y>_<z>                                          our shot struck an enemy there
//   GET /mark/kill/<x>_<y>_<z>_<h|b>                                   ... and killed them (h: a headshot)
//   GET /mark/points/<n>[_<why>]                                       points won; why: the game's StatEvent behind them (ScoringTypeData.measuring, #104)
//   GET /mark/prompt/<V|K|M>_<x>_<y>_<z>_<name>   or /mark/prompt/-    a vehicle, a dropped kit, an M-COM in reach

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "wristglance.h"
#include "wristpanel.h"

namespace worldmarks {

using wristglance::Pose;
using wristglance::V3;

// The request's path from at on, percent-encoding undone, up to its space.
inline std::string Decoded(const char* at) {
    std::string out;
    auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (const char* r = at; *r && *r != ' ' && *r != '\r' && *r != '\n';) {
        char c = *r++;
        if (c == '%' && hex(r[0]) >= 0 && hex(r[1]) >= 0) {
            c = static_cast<char>(hex(r[0]) * 16 + hex(r[1]));
            r += 2;
        }
        out += c;
    }
    return out;
}

inline bool Finite(const float (&p)[3]) { return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]); }

// ---- People ----

inline constexpr int kMostPeople = 48;

struct Person {
    char kind = 'T';  // S our squad, T our team, E a spotted enemy, D a teammate down who can be revived (the owner, 2026-12-22)
    int id = -1;      // the player's
    float pos[3] = {};
};
struct People {
    int count = 0;
    Person item[kMostPeople];
};

inline bool ParsePeople(const char* line, People& out) {
    out = People{};
    const std::string s = Decoded(line);
    if (s == "-")
        return true;
    for (size_t at = 0; at < s.size() && out.count < kMostPeople;) {
        const size_t end = s.find('_', at);
        const std::string entry = s.substr(at, end == std::string::npos ? std::string::npos : end - at);
        Person p;
        if (std::sscanf(entry.c_str(), "%c,%d,%f,%f,%f", &p.kind, &p.id, &p.pos[0], &p.pos[1], &p.pos[2]) == 5 && (p.kind == 'S' || p.kind == 'T' || p.kind == 'E' || p.kind == 'D') &&
            Finite(p.pos))
            out.item[out.count++] = p;
        if (end == std::string::npos)
            break;
        at = end + 1;
    }
    return out.count > 0;
}

// Where each one is now: told a few times a second, carried smoothly from one telling to the next; a new one fades in, one no longer told fades out.
class Crowd {
public:
    struct Shown {
        char kind = 'T';
        int id = -1;
        float pos[3] = {};
        float level = 0.0f;  // 0-1
    };
    void Tell(const People& people, uint64_t now) {
        const float span = told_ ? Clamp(static_cast<float>(now - told_) * 0.001f * 1.1f, 0.05f, 0.7f) : 0.1f;
        told_ = now;
        for (Track& t : track_) {
            // (Nothing fades while nothing is drawn: one not told for kForget is dropped here, or the next look would flash them where they were.)
            if (t.used && now - t.since > kForget)
                t.used = false;
            t.here = false;
        }
        for (int i = 0; i < people.count; ++i) {
            const Person& p = people.item[i];
            Track* at = nullptr;
            for (Track& t : track_)
                if (t.used && t.id == p.id)
                    at = &t;
            if (!at)
                for (Track& t : track_)
                    if (!t.used) {
                        at = &t;
                        t = Track{};
                        t.used = true, t.id = p.id;
                        std::memcpy(t.from, p.pos, sizeof(t.from));
                        break;
                    }
            if (!at)
                continue;
            float was[3];
            Place(*at, now, was);
            const float d2 = (was[0] - p.pos[0]) * (was[0] - p.pos[0]) + (was[1] - p.pos[1]) * (was[1] - p.pos[1]) + (was[2] - p.pos[2]) * (was[2] - p.pos[2]);
            std::memcpy(at->from, at->fresh || d2 > kJump * kJump ? p.pos : was, sizeof(at->from));  // (a new life elsewhere isn't a slide across the map)
            std::memcpy(at->to, p.pos, sizeof(at->to));
            at->kind = p.kind, at->since = now, at->span = span, at->here = true, at->fresh = false;
        }
    }
    // All shown now, seconds after the last call; returns how many. Nothing told for kStale ms: gone.
    int Now(uint64_t now, float seconds, Shown (&out)[kMostPeople]) {
        int n = 0;
        for (Track& t : track_) {
            if (!t.used)
                continue;
            const bool here = t.here && now - told_ < kStale;
            t.level = Clamp(t.level + (here ? seconds / 0.12f : -seconds / 0.20f), 0.0f, 1.0f);
            if (!here && t.level <= 0.0f) {
                t.used = false;
                continue;
            }
            out[n].kind = t.kind, out[n].id = t.id, out[n].level = t.level;
            Place(t, now, out[n].pos);
            ++n;
        }
        return n;
    }

private:
    static constexpr float kJump = 12.0f;
    static constexpr uint64_t kStale = 2500, kForget = 2500;
    struct Track {
        bool used = false, here = false, fresh = true;
        char kind = 'T';
        int id = -1;
        float from[3] = {}, to[3] = {}, span = 0.1f, level = 0.0f;
        uint64_t since = 0;
    };
    static float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
    static void Place(const Track& t, uint64_t now, float (&out)[3]) {
        const float k = Clamp(static_cast<float>(now - t.since) * 0.001f / t.span, 0.0f, 1.0f);
        for (int i = 0; i < 3; ++i)
            out[i] = t.from[i] + (t.to[i] - t.from[i]) * k;
    }
    Track track_[kMostPeople];
    uint64_t told_ = 0;
};

inline constexpr float kOverHead = 2.15f;  // the mark this far above a soldier's feet, metres

// ---- Hits ----

struct Hit {
    bool used = false, kill = false;
    float pos[3] = {};
    uint64_t at = 0;
};
inline constexpr uint64_t kHitMs = 350, kKillMs = 900;

class Hits {
public:
    void Add(const float (&pos)[3], bool kill, uint64_t now) {
        // (Two lines, two HTTP calls: a kill's own hit may come just after it. A kill turns that enemy's last mark red where it is.)
        Hit* near_ = nullptr;
        for (Hit& h : hit_)
            if (h.used && now - h.at < 400 && Apart2(h.pos, pos) < 2.25f && (!near_ || h.at >= near_->at))
                near_ = &h;
        if (!kill && near_ && near_->kill)
            return;
        if (kill && near_) {
            near_->kill = true, near_->at = now;
            return;
        }
        Hit* to = &hit_[0];
        for (Hit& h : hit_) {
            if (!h.used) {
                to = &h;
                break;
            }
            if (h.at < to->at)
                to = &h;
        }
        to->used = true, to->kill = kill, to->at = now;
        std::memcpy(to->pos, pos, sizeof(to->pos));
    }
    // i's strength now: whole at once, gone over its last third. 0: none.
    float Level(int i, uint64_t now) {
        Hit& h = hit_[i];
        if (!h.used)
            return 0.0f;
        const uint64_t life = h.kill ? kKillMs : kHitMs, age = now - h.at;
        if (age >= life) {
            h.used = false;
            return 0.0f;
        }
        const float left = static_cast<float>(life - age) / (static_cast<float>(life) / 3.0f);
        return left > 1.0f ? 1.0f : left;
    }
    const Hit& At(int i) const { return hit_[i]; }
    bool Any() const {
        for (const Hit& h : hit_)
            if (h.used)
                return true;
        return false;
    }
    static constexpr int kMost = 8;

private:
    static float Apart2(const float (&a)[3], const float (&b)[3]) {
        return (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]);
    }
    Hit hit_[kMost];
};

// "<x>_<y>_<z>" with "_<h|b>" after it or not.
inline bool ParsePoint(const char* line, float (&pos)[3], char* word = nullptr) {
    const std::string s = Decoded(line);
    char w = 0;
    const int n = std::sscanf(s.c_str(), "%f_%f_%f_%c", &pos[0], &pos[1], &pos[2], &w);
    if (word)
        *word = w;
    return n >= 3 && Finite(pos);
}

// ---- Points ----

// The words for points other than a kill's (#104: "a revive, a resupply, a capture, an assist, a spot ... show the points without the reason"), by the
// game's StatEvent (VU's enum: docs.veniceunleashed.net/vext/ref/fb/statevent), as the game's own HUD names them. Nothing for a kill's own and its
// headshot's (Score::Kill says those) and for one not known here (the points alone, as before).
inline const char* Reason(int stat) {
    switch (stat) {
    case 4: return "DISTANCE BONUS";
    case 8: return "AVENGER KILL";
    case 9: return "SAVIOR KILL";
    case 10: case 11: case 12: return "DRIVER ASSIST";
    case 13: case 14: case 15: return "PASSENGER ASSIST";
    case 16: case 143: return "ROAD KILL";
    case 18: case 116: return "DOUBLE KILL";
    case 19: return "TRIPLE KILL";
    case 20: return "MULTI KILL";
    case 21: return "POST MORTEM";
    case 22: case 23: return "KILL STREAK";
    case 25: return "COMEBACK";
    case 26: return "SQUAD WIPE";
    case 27: case 28: return "NEMESIS KILL";
    case 34: case 35: case 36: case 37: case 38: return "DESTROYED";
    case 39: return "EXPLOSIVE DESTROYED";
    case 40: return "DISABLED";
    case 42: return "DAMAGE ASSIST";
    case 54: return "BEST SQUAD";
    case 57: case 58: case 118: return "SPOT ASSIST";
    case 59: return "SUPPRESSION ASSIST";
    case 60: case 61: case 62: case 133: return "HEAL";
    case 63: case 64: case 65: case 66: case 67: case 68: case 69: return "REVIVE";
    case 70: case 71: case 72: return "RESUPPLY";
    case 73: return "KILL ASSIST";
    case 74: case 75: case 76: return "REPAIR";
    case 77: return "DESTROY ASSIST";
    case 80: case 111: case 120: return "FLAG CAPTURED";
    case 81: case 112: case 122: return "CAPTURE ASSIST";
    case 82: case 113: return "FLAG NEUTRALIZED";
    case 83: case 114: return "NEUTRALIZE ASSIST";
    case 84: return "FLAG DEFEND";
    case 85: return "FLAG ATTACK";
    case 86: return "M-COM ARMED";
    case 87: return "M-COM DISARMED";
    case 88: return "M-COM DESTROYED";
    case 89: return "M-COM DEFEND";
    case 90: return "M-COM ATTACK";
    case 91: case 92: case 93: case 94: return "ORDER FOLLOWED";
    case 95: return "RANK UP";
    case 97: case 98: case 141: return "DOG TAG";
    case 99: case 100: return "SQUAD SPAWN";
    case 102: return "AWARD";
    case 123: return "FLAG PICKED UP";
    case 125: return "FLAG RETURNED";
    case 126: case 127: return "CARRIER ASSIST";
    case 129: return "CARRIER SAVIOR";
    case 131: return "CARRIER KILL";
    default: return "";
    }
}

// Points won close together are one sum, as the game's own (a kill's 100 and its headshot's 10: 110). Under them a kill's words, or else the last
// reason told (Reason).
// And the column (#127, the owner 2026-12-22: "make the text stack in a column when new text flies in"): under the sum, each event of the burst a
// line of its own ("HEADSHOT 110", "SUPPRESSION ASSIST 25"), the newest on top flying in from the side, the older pushed down a line; the oldest past
// kLines slides out fading. A kill's points and its word are one line (they come within kPair of each other, either first); a reason told again
// soon after adds to its line (two resupplies: RESUPPLY 20).
// How long (the owner, 2026-12-27: at least twice as long as the 2 s they had, set in the VR settings): kShow after the last of them, or SetShow's. A
// new sum starts kJoin after the last, as before, but the lines still in their time stay under it: each is seen that long, whatever comes after.
class Score {
public:
    static constexpr uint64_t kShow = 4000, kFade = 400, kJoin = 1500;
    static constexpr uint64_t kShowLeast = 1000, kShowMost = 20000;
    static constexpr int kLines = 4;
    static constexpr uint64_t kFly = 180, kPair = 300;
    struct Line {
        std::string words;  // a kill's word or the reason; "" points with none (yet)
        int points = 0;
        bool kill = false;
        uint64_t at = 0;    // when it came (merges don't move it)
        uint64_t seen = 0;  // when it last changed: up for the show time from here
    };
    // A line's place in the column now: slot 0 the newest's (under the sum), fractions while they move; fly 0 still coming in from the side, 1 in
    // place; alpha its own (the column's as a whole is Level's).
    struct Placed {
        std::string text;
        float slot = 0.0f, fly = 1.0f, alpha = 1.0f;
    };
    void SetShow(uint64_t ms) { show_ = ms < kShowLeast ? kShowLeast : ms > kShowMost ? kShowMost : ms; }
    void Add(int points, uint64_t now, int stat = -1) {
        if (points == 0 || points < -10000 || points > 10000)
            return;
        Open(now);
        points_ += points;
        const char* why = Reason(stat);
        if (*why)
            reason_ = why;
        Line* last = count_ ? &lines_[0] : nullptr;
        if (!*why && last && now - last->at <= kPair && (last->words.empty() || last->kill))
            last->points += points, last->seen = now;  // (a kill's points with its word, either first, and a headshot's bonus with them)
        else if (*why && last && last->at >= sumAt_ && last->words == why && !last->kill)  // (never onto an earlier sum's line)
            last->points += points, last->seen = now;
        else
            Push({why, points, false, now, now});
    }
    void Kill(bool head, uint64_t now) {
        Open(now);
        ++kills_;
        head_ = head_ || head;
        Line* last = count_ ? &lines_[0] : nullptr;
        if (last && now - last->at <= kPair && last->words.empty()) {
            last->words = head ? "HEADSHOT" : "KILL";
            last->kill = true;
            last->seen = now;
        } else {
            Push({head ? "HEADSHOT" : "KILL", 0, true, now, now});
        }
    }
    // The column now: up to kLines + 1 lines (the last one sliding out), newest first.
    int Column(uint64_t now, Placed (&out)[kLines + 1]) const {
        if (!at_ || now - at_ >= show_)
            return 0;
        auto ease = [](float t) { return t <= 0.0f ? 0.0f : t >= 1.0f ? 1.0f : 1.0f - (1.0f - t) * (1.0f - t); };
        const float push = count_ ? ease(static_cast<float>(now - lines_[0].at) / kFly) : 1.0f;
        int n = 0;
        for (int i = 0; i < count_; ++i) {
            const Line& l = lines_[i];
            Placed& p = out[n];
            p.text = l.points ? (l.words.empty() ? "" : l.words + " ") + (l.points > 0 ? "+" : "") + std::to_string(l.points) : l.words;
            if (p.text.empty())
                continue;
            p.fly = i == 0 ? push : 1.0f;
            p.slot = i == 0 ? 0.0f : static_cast<float>(i) - 1.0f + push;
            p.alpha = i == 0 ? push : i == kLines ? 1.0f - push : 1.0f;
            ++n;
        }
        return n;
    }
    float Level(uint64_t now) const {
        if (!at_ || (points_ == 0 && kills_ == 0) || now - at_ >= show_)
            return 0.0f;
        const float in = static_cast<float>(now - from_) / 80.0f, out = static_cast<float>(show_ - (now - at_)) / kFade;
        const float l = in < out ? in : out;
        return l > 1.0f ? 1.0f : l;
    }
    std::string Big() const {
        if (points_ == 0)
            return {};
        char t[16];
        std::snprintf(t, sizeof(t), "%+d", points_);
        return t;
    }
    std::string Small() const { return kills_ > 1 ? std::to_string(kills_) + " KILLS" : head_ ? "HEADSHOT" : kills_ ? "KILL" : reason_; }

private:
    void Open(uint64_t now) {
        if (!at_ || now - at_ >= kJoin) {
            if (!at_ || now - at_ >= show_)
                from_ = now;  // (nothing up: faded in; else it's up already)
            points_ = kills_ = 0, head_ = false, reason_.clear();
            while (count_ && now - lines_[count_ - 1].seen >= show_)  // (the oldest last)
                --count_;
            sumAt_ = now;
        }
        at_ = now;
    }
    void Push(const Line& l) {
        for (int i = (count_ < kLines + 1 ? count_ : kLines); i > 0; --i)
            lines_[i] = lines_[i - 1];
        lines_[0] = l;
        count_ = count_ < kLines + 1 ? count_ + 1 : kLines + 1;
    }
    Line lines_[kLines + 1];
    int count_ = 0;
    int points_ = 0, kills_ = 0;
    bool head_ = false;
    std::string reason_;
    uint64_t at_ = 0, from_ = 0, sumAt_ = 0, show_ = kShow;
};

// A gun the hands don't fully know, said where the points go as it comes into the hands (#107, the owner: "it is fairly unclear which weapons work
// currently"): its name, and under it what isn't done yet (gunstatus::Limit). The same gun again within kAgain is not said again, so a switch back and
// forth doesn't keep saying it; points won meanwhile take the place (worldmarks.cpp draws them first).
class Notice {
public:
    static constexpr uint64_t kShow = 3000, kFade = 400, kAgain = 60000;
    // Each frame: the gun in the hands (its name, its words; "" for none or one that's done).
    void Hands(const std::string& name, const char* limit, uint64_t now) {
        if (name == held_)
            return;
        held_ = name;
        if (name.empty() || !limit || !*limit)
            return;
        for (const Said& s : said_)
            if (s.name == name && now - s.at < kAgain)
                return;
        said_[next_++ % 4] = {name, now};
        name_ = name, limit_ = limit, at_ = now;
    }
    // Said now, whatever the gun (the owner, 2026-12-22: "a small pop up when you try and grab for a magazine and you are empty"): shown kShow;
    // the same words again while they're up keep them up, from the start of the fade-in only the first time.
    void Say(const std::string& big, const std::string& words, uint64_t now) {
        if (big == name_ && words == limit_ && Level(now) > 0.0f) {
            at_ = now - (now - at_ < 80 ? now - at_ : 80);  // (kept up, not faded in again)
            return;
        }
        name_ = big, limit_ = words, at_ = now;
    }
    float Level(uint64_t now) const {
        if (!at_ || now - at_ >= kShow)
            return 0.0f;
        const float in = static_cast<float>(now - at_) / 80.0f, out = static_cast<float>(kShow - (now - at_)) / kFade;
        const float l = in < out ? in : out;
        return l > 1.0f ? 1.0f : l;
    }
    const std::string& Big() const { return name_; }
    const std::string& Small() const { return limit_; }

private:
    struct Said {
        std::string name;
        uint64_t at = 0;
    };
    Said said_[4];
    unsigned next_ = 0;
    std::string held_, name_, limit_;
    uint64_t at_ = 0;
};

inline constexpr int kNoticeBig = 44, kNoticeSmall = 24;  // its two lines' heights in the points' 256 by 128 picture

inline constexpr float kScoreWidth = 0.15f;    // the points' panel, metres
inline constexpr float kScoreBack = 0.05f;     // ... its middle this far back from the muzzle along the barrel
inline constexpr float kScoreTucked = 0.016f;  // ... its near edge this far behind the gun's outline
inline constexpr float kOutlineMost = 0.15f;   // ... looked for this far out at most
inline constexpr float kScoreBehind = 0.05f;   // ... and it stands this far further from the eyes than the barrel
inline constexpr float kBarrelRadius = 0.013f, kGuardRadius = 0.034f;  // the barrel, and the handguard from kGuardFrom behind the muzzle
inline constexpr float kGuardFrom = 0.22f;
inline constexpr float kStock = 0.25f, kFaceClear = 0.12f;  // the stock, behind the grip the gun's length is measured to

// The least distance between the stretches p-q and a-b, and how far along p-q (0-1) it is.
inline float Apart(const V3& p, const V3& q, const V3& a, const V3& b, float* along = nullptr) {
    const V3 d1{q.x - p.x, q.y - p.y, q.z - p.z}, d2{b.x - a.x, b.y - a.y, b.z - a.z}, r{p.x - a.x, p.y - a.y, p.z - a.z};
    const auto dot = [](const V3& u, const V3& v) { return u.x * v.x + u.y * v.y + u.z * v.z; };
    const auto unit = [](float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; };
    const float aa = dot(d1, d1), ee = dot(d2, d2), f = dot(d2, r), c = dot(d1, r), bb = dot(d1, d2), den = aa * ee - bb * bb;
    float s = den > 1e-9f ? unit((bb * f - c * ee) / den) : 0.0f;
    float t = ee > 1e-9f ? (bb * s + f) / ee : 0.0f;
    if (t < 0.0f || t > 1.0f) {
        t = unit(t);
        s = aa > 1e-9f ? unit((bb * t - c) / aa) : 0.0f;
    }
    if (along)
        *along = s;
    const V3 w{r.x + d1.x * s - d2.x * t, r.y + d1.y * s - d2.y * t, r.z + d1.z * s - d2.z * t};
    return std::sqrt(dot(w, w));
}

// How much of a point is seen from eye past the gun (1 all, 0 hidden): the gun taken as a thin round barrel and, on a long gun, a thicker rest of it
// (handguard, receiver, stock), that up to kFaceClear from the eye: a stock at the cheek hides nothing ahead.
inline float SeenPast(const V3& eye, const V3& point, const V3& muzzle, const V3& back, float gunLength) {
    const auto at = [&](float m) { return V3{muzzle.x + back.x * m, muzzle.y + back.y * m, muzzle.z + back.z * m}; };
    const auto past = [&](float from, float to, float radius) {
        const float k = (Apart(eye, point, at(from), at(to)) - radius) / 0.003f + 0.5f;  // (its edge 3 mm soft)
        return k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
    };
    const float thin = past(0.0f, gunLength < kGuardFrom ? gunLength : kGuardFrom, kBarrelRadius);
    if (gunLength <= 0.4f)
        return thin;
    float end = gunLength + kStock;
    const V3 toEye{eye.x - muzzle.x, eye.y - muzzle.y, eye.z - muzzle.z};
    const float eyeAlong = toEye.x * back.x + toEye.y * back.y + toEye.z * back.z;
    end = end < eyeAlong - kFaceClear ? end : eyeAlong - kFaceClear;
    if (end <= kGuardFrom)
        return thin;
    const float thick = past(kGuardFrom, end, kGuardRadius);
    return thin < thick ? thin : thick;
}

// The points' panel beside the barrel's end: muzzle and back (a unit vector from the muzzle to the stock) in the room, hand 1 the right: to the
// right of the gun as the eyes see it, 0 the left: to the left. Its near edge sits kScoreTucked inside the gun's outline as seen from between the eyes
// (looked along, the handguard nearer the eyes covers far more than the barrel does), so about as much is hidden however the gun is held.
inline wristpanel::Quad ScoreQuad(const V3& muzzle, const V3& back, const V3& eye, int hand, float gunLength, float shape) {
    V3 c{muzzle.x + back.x * kScoreBack, muzzle.y + back.y * kScoreBack, muzzle.z + back.z * kScoreBack};
    const V3 right = wristpanel::Facing(c, eye, shape, kScoreWidth).right;
    const V3 away{c.x - eye.x, c.y - eye.y, c.z - eye.z};
    const float l = std::sqrt(away.x * away.x + away.y * away.y + away.z * away.z), k = l > 1e-4f ? kScoreBehind / l : 0.0f;
    c = {c.x + away.x * k, c.y + away.y * k, c.z + away.z * k};
    const float side = hand == 0 ? -1.0f : 1.0f;
    const auto off = [&](float m) { return V3{c.x + right.x * side * m, c.y + right.y * side * m, c.z + right.z * side * m}; };
    float outline = 0.0f;
    while (outline < kOutlineMost && SeenPast(eye, off(outline), muzzle, back, gunLength) < 0.5f)
        outline += 0.003f;
    return wristpanel::Facing(off(outline - kScoreTucked + kScoreWidth * 0.5f), eye, shape, kScoreWidth);
}

// ---- The prompt ----

struct Prompt {
    char kind = 0;  // V a vehicle, K a dropped kit, M an M-COM; 0 none
    float pos[3] = {};
    std::string name;
};
inline bool ParsePrompt(const char* line, Prompt& out) {
    out = Prompt{};
    const std::string s = Decoded(line);
    if (s == "-")
        return true;
    Prompt p;
    int used = 0;
    if (std::sscanf(s.c_str(), "%c_%f_%f_%f_%n", &p.kind, &p.pos[0], &p.pos[1], &p.pos[2], &used) != 4 || used <= 0 || !Finite(p.pos) ||
        (p.kind != 'V' && p.kind != 'K' && p.kind != 'M'))
        return false;
    for (const char c : s.substr(static_cast<size_t>(used)))
        if (p.name.size() < 24 && ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == ' '))
            p.name += c == '_' ? ' ' : c;
    out = p;
    return true;
}
// What the headset's player does for it, the button first. #128: with [together] y_menu (the default) the left X is the game's interact (E) for every
// prompt, and Y the menu: the M-COM's said Y, which opened the menu. Without it (x_menu's layout, or the campaign's): Y uses, X held takes a kit.
inline const char* Button(const Prompt& p, bool yMenu = true) { return yMenu ? "X" : p.kind == 'K' ? "X" : "Y"; }
inline std::string Words(const Prompt& p) {
    if (p.kind == 'K')
        return "Hold: swap kit";
    if (p.kind == 'M')
        return "Hold: use M-COM";
    static const struct { const char *is, *says; } kNames[] = {{"BMP2", "BMP-2M"}, {"LAV25", "LAV-25"}, {"M1A2", "M1 Abrams"}, {"M1Abrams", "M1 Abrams"}, {"T90", "T-90A"},
                                                               {"AAV-7A1", "AAV-7A1"}, {"HumveeArmored", "Humvee"}, {"GAZ-3937 Vodnik", "Vodnik"}};
    for (const auto& n : kNames)
        if (p.name == n.is)
            return std::string("Enter ") + n.says;
    return p.name.empty() ? "Enter vehicle" : "Enter " + p.name;
}

// ---- Where in the view ----

// A panel at a place in the head's axes (objmarks ToHead), degrees wide whatever its distance, its picture height over width shape. False: behind the
// eyes or nearer than nearest metres.
inline bool QuadAt(const Pose& head, const V3& local, float degrees, float shape, float nearest, wristpanel::Quad& out) {
    const float l = std::sqrt(local.x * local.x + local.y * local.y + local.z * local.z);
    if (!(l >= nearest) || !std::isfinite(l) || -local.z < 0.2f * l)
        return false;
    out = wristpanel::AheadOfHead(head, local, shape, 2.0f * l * std::tan(degrees * 0.5f * 0.01745329f));
    return true;
}

// A person's mark gets smaller with distance, down to a size still seen.
inline float PersonDegrees(float metres) {
    const float d = 2.0f - metres * 0.0125f;
    return d < 1.1f ? 1.1f : d;
}

// ---- Pictures (RGBA8, premultiplied, kMark square) ----

inline constexpr int kMark = 64;
inline constexpr unsigned char kSquadInk[3] = {110, 230, 90}, kTeamInk[3] = {70, 170, 255}, kEnemyInk[3] = {255, 96, 40};
inline constexpr unsigned char kHitInk[3] = {255, 255, 255}, kKillInk[3] = {255, 50, 40};
inline constexpr unsigned char kReviveInk[3] = {90, 235, 120};  // a teammate down, for a medic: BF3's revive green

inline void Put(unsigned char* p, const unsigned char* ink, float cover, float edge) {
    // The ink over its dark edge, both over nothing.
    const float dark = edge > cover ? edge : cover;
    for (int k = 0; k < 3; ++k)
        p[k] = static_cast<unsigned char>(std::lround(ink[k] * cover));
    p[3] = static_cast<unsigned char>(std::lround(255.0f * (cover + (1.0f - cover) * dark * 0.65f)));
}
inline float Unit(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

// A mark over a head: a solid arrowhead pointing down at them.
inline void PersonPicture(const unsigned char* ink, unsigned char (&rgba)[kMark * kMark * 4]) {
    for (int y = 0; y < kMark; ++y)
        for (int x = 0; x < kMark; ++x) {
            const float px = std::fabs(x + 0.5f - kMark * 0.5f), py = y + 0.5f;
            // Inside: below the top edge (y 12) and above the sides running from (24, 12) down to the point (0, 52).
            const float top = py - 12.0f, side = (24.0f * (52.0f - py) - 40.0f * px) / std::sqrt(24.0f * 24.0f + 40.0f * 40.0f);
            const float in = top < side ? top : side;
            Put(&rgba[(y * kMark + x) * 4], ink, Unit(in + 0.5f), Unit(in + 4.5f));
        }
}
// A teammate down who can be revived, for a medic: a cross in a ring (BF3's own revive icon is gone with the names over people, kNames).
inline void RevivePicture(const unsigned char* ink, unsigned char (&rgba)[kMark * kMark * 4]) {
    for (int y = 0; y < kMark; ++y)
        for (int x = 0; x < kMark; ++x) {
            const float px = std::fabs(x + 0.5f - kMark * 0.5f), py = std::fabs(y + 0.5f - kMark * 0.5f);
            const float r = std::sqrt(px * px + py * py);
            const float ring = 3.0f - std::fabs(r - 27.0f);
            // The cross: arms 7 wide each side of the middle, 17 long.
            const float bar = [](float a, float b) { const float w = 7.0f - a, l = 17.0f - b; return w < l ? w : l; }(px, py);
            const float bar2 = [](float a, float b) { const float w = 7.0f - a, l = 17.0f - b; return w < l ? w : l; }(py, px);
            const float cross = bar > bar2 ? bar : bar2;
            const float in = ring > cross ? ring : cross;
            Put(&rgba[(y * kMark + x) * 4], ink, Unit(in + 0.5f), Unit(in + 4.5f));
        }
}
// A hit's mark: the four strokes of BF3's own, open in the middle.
inline void HitPicture(const unsigned char* ink, unsigned char (&rgba)[kMark * kMark * 4]) {
    for (int y = 0; y < kMark; ++y)
        for (int x = 0; x < kMark; ++x) {
            const float px = std::fabs(x + 0.5f - kMark * 0.5f), py = std::fabs(y + 0.5f - kMark * 0.5f);
            float along = (px + py) * 0.70710678f, across = std::fabs(px - py) * 0.70710678f;
            along = along < 11.0f ? 11.0f - along : along > 33.0f ? along - 33.0f : 0.0f;
            const float d = std::sqrt(along * along + across * across);
            Put(&rgba[(y * kMark + x) * 4], ink, Unit(2.8f - d + 0.5f), Unit(2.8f - d + 3.5f));
        }
}

// The parts of the game's HUD taken off when wrist_panels has them elsewhere or the owner wants them gone (objmarks.h Without adds the objectives'
// icons): the squad list, the kill feed, the chat, the soldier's crosshair; the hit marker, the points and the use prompt are drawn where they belong
// instead; the names over people (no widget: the client Lua's UI hook) are the brow's marks.
inline constexpr char kGone[] = "SquadList LogMessage ChatLog TextField Crosshair Hitindicator ScoreAggregator InteractionManager";
inline constexpr char kNames[] = "Nametags";

}  // namespace worldmarks
