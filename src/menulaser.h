#pragma once
// The laser in the menus: a line from the hand that points to where it meets the game's menu or the VR SETTINGS panel, the game's own pointer put there, and
// the trigger its left button. The owner, 2026-12-22: "let's make the navigation for the vanilla menu also working with like lasers, like aiming down ... I
// call it laser pointing, and trigger would be like the activate, like the click, basically, like clicking a mouse."
//
//   which hand   the right one; the left once its trigger is pulled (that pull only takes the line over: it clicks nothing, the line wasn't there to see)
//   steadied     a hand shakes 0.2 to 0.3 degrees at 8 to 12 times a second: the line follows a still hand slowly and a moving one at once (Steady)
//   the click    begins only on the menu or the panel, where the line stood as the finger began to pull (the pull itself moves the hand); held, the pointer
//                stays put until the line goes kDrag away (a slider of the game's OPTIONS); begun outside, it does nothing till the trigger is let go
//   from play    a trigger already pulled as the menu comes up clicks nothing till it was let go; after the menu closes no trigger reaches the game till
//                then either (Owns: under kLet, the fire button's own way up; a finger resting on the trigger is play's), so RETURN TO GAME fires no shot
//   the stick    whichever moved last has the row: with the stick used the pointer rests where it is, till the line has moved kWake from there
// Pure: no call of the game's or of the headset's (tools/vrmenutest.cpp runs it); src/vrmenu.cpp runs it in the game. Places in metres, the room's axes:
// x right, y up, z back; turns as x y z w.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace menulaser {

constexpr float kDeg = 0.01745329252f;

struct Vec {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
inline Vec operator+(const Vec& a, const Vec& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator-(const Vec& a, const Vec& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec operator*(const Vec& a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float Dot(const Vec& a, const Vec& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec Cross(const Vec& a, const Vec& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Length(const Vec& a) { return std::sqrt(Dot(a, a)); }
inline Vec Unit(const Vec& a) {
    const float l = Length(a);
    return l > 1e-9f ? a * (1.0f / l) : Vec{0.0f, 0.0f, -1.0f};
}
inline bool Finite(const Vec& a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }

struct Turn {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};
inline Vec Rotate(const Turn& q, const Vec& v) {
    const Vec u{q.x, q.y, q.z}, t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
inline Turn FromAxes(const Vec& right, const Vec& up, const Vec& back) {  // (the three at right angles, each one long)
    const float m00 = right.x, m10 = right.y, m20 = right.z, m01 = up.x, m11 = up.y, m21 = up.z, m02 = back.x, m12 = back.y, m22 = back.z;
    const float trace = m00 + m11 + m22;
    Turn q;
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s};
    } else if (m00 > m11 && m00 > m22) {
        const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        q = {0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
    } else if (m11 > m22) {
        const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        q = {(m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s};
    } else {
        const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        q = {(m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s};
    }
    return q;
}
inline float Between(const Vec& a, const Vec& b) { return std::atan2(Length(Cross(a, b)), Dot(a, b)); }  // radians, of any two directions

// A flat rectangle standing in the room, its face along its own +z.
struct Sheet {
    Turn turn;
    Vec at;  // its middle
    float width = 0.0f, height = 0.0f;
    Vec Point(float u, float v, float off = 0.0f) const {  // u 0 left to 1 right, v 0 top to 1 bottom; off metres before its face
        return at + Rotate(turn, {(u - 0.5f) * width, (0.5f - v) * height, off});
    }
};

struct Hit {
    bool on = false;
    float u = 0.0f, v = 0.0f, away = 0.0f;
};
// Where a line meets it, from its face's side only.
inline Hit Cast(const Vec& from, const Vec& way, const Sheet& s) {
    Hit h;
    if (!(s.width > 0.0f) || !(s.height > 0.0f) || !Finite(from) || !Finite(way))
        return h;
    const Vec n = Rotate(s.turn, {0.0f, 0.0f, 1.0f});
    const float toward = Dot(way, n), before = Dot(from - s.at, n);
    if (toward > -1e-4f || before <= 0.0f)
        return h;
    h.away = -before / toward;
    const Vec p = from + way * h.away - s.at;
    h.u = Dot(p, Rotate(s.turn, {1.0f, 0.0f, 0.0f})) / s.width + 0.5f;
    h.v = 0.5f - Dot(p, Rotate(s.turn, {0.0f, 1.0f, 0.0f})) / s.height;
    h.on = h.u >= 0.0f && h.u <= 1.0f && h.v >= 0.0f && h.v <= 1.0f;
    return h;
}

// ---- Where the two stand ----
constexpr float kMenuAway = 1.6f;      // metres from the eyes to the game's menu
// The two's letters alike, as the owner's drawing has them (seen in the game with 50 and 35 on 2026-12-22: the game's words were 0.6 of the panel's), and both
// in view at once without a turn of the head: the pause menu's own words and picture begin at kWordsFrom of its sheet and the panel ends 61.6 degrees right of
// its middle, so with the sheet kPairLeft to the left the two reach as far left as right, 43 degrees (a Quest 2 shows some 47).
constexpr float kMenuWide = 62.0f;     // degrees it takes across (all its words inside 60)
constexpr float kPanelWide = 30.0f;    // the panel's
constexpr float kWordsFrom = 0.11f, kPairLeft = 18.25f;
constexpr float kGap = 3.0f;           // degrees between the two, seen from the middle
constexpr float kMostTilt = 15.0f;     // looked up or down more than this as it opens: no further

// Straight ahead of where the head looks (left: that many degrees left of there), upright, turned to the eyes. shape: width over height.
inline Sheet PlaceMenu(const Vec& eyes, const Turn& head, float shape, float left = 0.0f) {
    const Vec look = Rotate(head, {0.0f, 0.0f, -1.0f});
    Vec level{look.x, 0.0f, look.z};
    if (Length(level) < 0.05f)  // (looking straight up or down: by the head's own up or down)
        level = Rotate(head, {0.0f, look.y > 0.0f ? -1.0f : 1.0f, 0.0f}), level.y = 0.0f;
    level = Unit(level);
    const float by = left * kDeg;
    level = Vec{level.x * std::cos(by) + level.z * std::sin(by), 0.0f, level.z * std::cos(by) - level.x * std::sin(by)};
    const float pitch = std::clamp(std::asin(std::clamp(look.y, -1.0f, 1.0f)), -kMostTilt * kDeg, kMostTilt * kDeg);
    const Vec ahead = level * std::cos(pitch) + Vec{0.0f, std::sin(pitch), 0.0f};
    const Vec back = ahead * -1.0f, right = Unit(Cross({0.0f, 1.0f, 0.0f}, back));
    Sheet s;
    s.turn = FromAxes(right, Cross(back, right), back);
    s.at = eyes + ahead * kMenuAway;
    s.width = 2.0f * kMenuAway * std::tan(0.5f * kMenuWide * kDeg);
    s.height = s.width / shape;
    return s;
}

// The panel to the right of it: its left edge kGap past what the game's menu has there (rightAt: where on the menu's sheet its own things end, 0 left to 1
// right), at the menu's own distance from the eyes and turned to them, like the next page of an opened book: leaning any way never puts one over the other.
inline Sheet PlacePanel(const Sheet& menu, float away, float rightAt, float shape) {
    const Vec right = Rotate(menu.turn, {1.0f, 0.0f, 0.0f}), up = Rotate(menu.turn, {0.0f, 1.0f, 0.0f}), back = Rotate(menu.turn, {0.0f, 0.0f, 1.0f});
    const Vec eyes = menu.at + back * away;
    const float edge = std::atan((rightAt - 0.5f) * menu.width / away);
    const float at = edge + (kGap + 0.5f * kPanelWide) * kDeg;
    const Vec out = right * std::sin(at) - back * std::cos(at);
    Sheet s;
    s.turn = FromAxes(right * std::cos(at) + back * std::sin(at), up, out * -1.0f);
    s.at = eyes + out * away;
    s.width = 2.0f * away * std::tan(0.5f * kPanelWide * kDeg);
    s.height = s.width / shape;
    return s;
}

// ---- The line steadied ----
constexpr float kStillHz = 1.0f;     // a still hand is followed this fast (a low-pass's corner)
constexpr float kMoveHz = 22.0f;     // ... and this much faster for each radian a second it really turns
constexpr float kSpeedHz = 1.0f;     // the turning itself, read through this: a shake to and fro comes to nothing
struct Steady {
    bool have = false;
    Vec from, way, speed;
};
inline float Share(float hz, float dt) { return 1.0f - std::exp(-6.2831853f * hz * dt); }
inline void Step(Steady& s, const Vec& from, const Vec& way, float dt) {
    if (!s.have || Between(s.way, way) > 40.0f * kDeg || Length(from - s.from) > 0.5f || !(dt > 0.0f) || dt > 0.25f) {
        s = {true, from, Unit(way), {}};
        return;
    }
    const Vec turned = (Unit(way) - s.way) * (1.0f / dt);
    s.speed = s.speed + (turned - s.speed) * Share(kSpeedHz, dt);
    const float share = Share(kStillHz + kMoveHz * Length(s.speed), dt);
    s.way = Unit(s.way + (Unit(way) - s.way) * share);
    s.from = s.from + (from - s.from) * std::max(share, Share(4.0f, dt));
}

// ---- The click ----
constexpr float kPull = 0.6f, kLet = 0.4f;         // the trigger down past the one, up under the other (as the fire button's own)
constexpr float kTouch = 0.12f;                    // the finger begins to pull: the line's place from here is the click's
constexpr float kTouchKept = 3.0f;                 // ... unless it has gone further than this since (degrees)
constexpr double kTouchMs = 450.0;                 // ... or it is longer ago
constexpr float kDrag = 1.5f;                      // degrees the line may move with the trigger held before the pointer goes with it
constexpr float kWake = 1.2f;                      // degrees from where the stick took over till the line has the pointer again
constexpr double kFirstMs = 30.0;                  // the pointer is there this long before the button goes down: the game lights the row, then takes the click
constexpr double kWakeMs = 60.0;                   // ... the stick had the row: a little longer
constexpr double kLeastMs = 90.0;                  // the button is down at least this long, however quick the pull
constexpr double kSettleMs = 200.0;                // a menu up this long before a pull counts

enum class On : uint8_t { kNothing, kGame, kPanel };

struct Hand {
    bool there = false;  // its place known
    Vec from, way;       // where it points from, and which way
    float pull = 0.0f;   // its trigger, 0 to 1
};
struct In {
    double ms = 0.0;
    float dt = 0.0f;
    bool menu = false;          // a menu of the game's is up
    bool leftFirst = false;     // a left-hander's (his gun in the left hand as the menu came up): the left points first
    Hand hand[2];               // left, right
    const Sheet* game = nullptr;   // null: not shown (its picture not there yet)
    const Sheet* panel = nullptr;
    bool stick = false;         // the stick, or a button for it, moves the row this frame
};
struct Out {
    bool line = false;       // the line to be drawn
    int hand = 1;
    Vec from, way;           // steadied
    On on = On::kNothing;    // what it stands on
    float u = 0.0f, v = 0.0f, away = 0.0f;
    bool resting = false;    // the stick has the row: the line drawn faint
    bool move = false;       // the game's pointer to (u, v) now
    float moveU = 0.0f, moveV = 0.0f;
    bool button = false;     // the game's left button held
    bool press = false, hold = false, let = false;  // the panel's: at (panelU, panelV)
    float panelU = 0.0f, panelV = 0.0f;
    bool clicked = false;    // a click on the game's menu began this frame (for the log)
    bool missed = false;     // a pull with the line on neither
    bool took = false;       // the other hand took the line
};
struct State {
    bool up = false;
    double upAt = 0.0;
    int hand = -1;
    bool armed[2] = {}, down[2] = {};
    Steady steady;
    Vec lastWay;             // the pointer was last put by this, here
    float lastU = 0.0f, lastV = 0.0f;
    bool haveLast = false;
    bool rest = false;
    Vec restWay;
    // The finger as it began to pull
    bool touched = false;
    double touchAt = 0.0;
    Vec touchWay;
    On touchOn = On::kNothing;
    float touchU = 0.0f, touchV = 0.0f;
    // The click under way
    On click = On::kNothing;
    bool held = false, dragging = false;
    double pressAt = 0.0, buttonFrom = 0.0, buttonTo = 0.0;
    Vec clickWay;
    float clickU = 0.0f, clickV = 0.0f;
    bool guard[2] = {};      // the menu closed: this trigger isn't play's till it was let go
};

// Its place known, and a number: one that isn't would stay in the steadied line for good.
inline bool Known(const Hand& h) { return h.there && Finite(h.from) && Finite(h.way); }

// The triggers aren't play's: a menu is up, or one of them is still down from it.
inline bool Owns(const State& s, int hand) { return s.up || s.guard[hand ? 1 : 0]; }
inline bool OwnsAny(const State& s) { return s.up || s.guard[0] || s.guard[1]; }

inline Out Step(State& s, const In& in) {
    Out o;
    for (int h = 0; h < 2; ++h) {
        const float pull = std::isfinite(in.hand[h].pull) ? in.hand[h].pull : 0.0f;
        s.down[h] = pull > (s.down[h] ? kLet : kPull);
    }
    if (!in.menu) {
        if (s.up) {
            State fresh;
            for (int h = 0; h < 2; ++h)
                fresh.down[h] = s.down[h], fresh.guard[h] = in.hand[h].pull > kLet;
            fresh.hand = s.hand;
            s = fresh;
        }
        for (int h = 0; h < 2; ++h)
            if (s.guard[h] && !(in.hand[h].pull > kLet))
                s.guard[h] = false;
        return o;
    }
    if (!s.up) {
        const int was = s.hand;
        s = State{};
        s.up = true;
        s.upAt = in.ms;
        s.hand = in.leftFirst ? 0 : was >= 0 ? was : 1;
        for (int h = 0; h < 2; ++h)
            s.down[h] = in.hand[h].pull > kPull;
    }
    const bool settled = in.ms - s.upAt >= kSettleMs;
    bool edge[2] = {};
    for (int h = 0; h < 2; ++h) {
        if (!(in.hand[h].pull > kLet)) {
            s.armed[h] = true;
        } else if (s.armed[h] && s.down[h]) {
            s.armed[h] = false;
            edge[h] = settled;
        }
    }
    // The other hand takes the line with its trigger, or when the pointing one's place isn't known and its own is; never through a click.
    const int other = s.hand ? 0 : 1;
    if (!s.held && Known(in.hand[other]) && (edge[other] || !Known(in.hand[s.hand]))) {
        s.hand = other;
        s.steady.have = s.haveLast = s.touched = false;
        s.rest = false;
        edge[other] = false;
        o.took = true;
    }
    const int h = s.hand;
    o.hand = h;
    const Hand& hand = in.hand[h];
    if (in.stick && !s.held) {
        s.rest = true;
        s.restWay = s.steady.way;
    }
    if (!Known(hand)) {
        // (Its place lost with the button down: let go where the pointer is.)
        s.steady.have = s.touched = false;
        if (s.held && s.click == On::kPanel)
            o.let = true, o.panelU = s.clickU, o.panelV = s.clickV;
        s.held = false;
        o.button = s.click == On::kGame && in.ms < s.buttonTo && in.ms >= s.buttonFrom;
        if (s.click == On::kGame)
            o.move = true, o.moveU = s.clickU, o.moveV = s.clickV;
        if (!o.button)
            s.click = On::kNothing;
        return o;
    }
    Step(s.steady, hand.from, hand.way, in.dt);
    const Vec from = s.steady.from, way = s.steady.way;
    o.line = true;
    o.from = from, o.way = way;
    On on = On::kNothing;
    Hit hit;
    if (in.panel)
        if (const Hit p = Cast(from, way, *in.panel); p.on)
            on = On::kPanel, hit = p;
    if (in.game)
        if (const Hit g = Cast(from, way, *in.game); g.on && (on == On::kNothing || g.away < hit.away))
            on = On::kGame, hit = g;
    o.on = on, o.u = hit.u, o.v = hit.v, o.away = hit.away;
    bool woke = false;
    if (s.rest && (edge[h] || Between(way, s.restWay) > kWake * kDeg)) {
        s.rest = false;
        s.haveLast = false;
        woke = true;
    }
    o.resting = s.rest;

    // The finger begins to pull: the line's place now is what he means.
    if (hand.pull > kTouch && !s.touched) {
        s.touched = true;
        s.touchAt = in.ms;
        s.touchWay = way;
        s.touchOn = on, s.touchU = hit.u, s.touchV = hit.v;
    } else if (!(hand.pull > kTouch)) {
        s.touched = false;
    }

    if (edge[h] && !s.held) {
        const bool kept = s.touched && in.ms - s.touchAt <= kTouchMs && Between(way, s.touchWay) <= kTouchKept * kDeg;
        const On target = kept ? s.touchOn : on;
        const float u = kept ? s.touchU : hit.u, v = kept ? s.touchV : hit.v;
        if (target == On::kNothing) {
            o.missed = true;
        } else {
            s.held = true, s.dragging = false;
            s.click = target;
            s.clickU = u, s.clickV = v, s.clickWay = way;
            s.pressAt = in.ms;
            if (target == On::kGame) {
                s.buttonFrom = in.ms + (woke ? kWakeMs : kFirstMs);
                s.buttonTo = s.buttonFrom + kLeastMs;
                s.haveLast = false;
                o.clicked = true;
            } else {
                o.press = true, o.panelU = u, o.panelV = v;
            }
        }
    }
    if (s.held) {
        const bool still = s.down[h];
        if (!s.dragging && Between(way, s.clickWay) > kDrag * kDeg)
            s.dragging = true;
        // (Off the sheet's edge a drag goes on along it.)
        const Sheet* sheet = s.click == On::kGame ? in.game : in.panel;
        if (s.dragging && sheet) {
            const Hit d = Cast(from, way, *sheet);
            if (d.away > 0.0f)
                s.clickU = std::clamp(d.u, 0.0f, 1.0f), s.clickV = std::clamp(d.v, 0.0f, 1.0f);
        }
        if (s.click == On::kPanel) {
            o.panelU = s.clickU, o.panelV = s.clickV;
            o.hold = still && !o.press;
            o.let = !still;
        }
        if (!still) {
            s.held = false;
            if (s.click == On::kGame && in.ms > s.buttonTo)
                s.buttonTo = in.ms;
            s.haveLast = false;
        }
        // (The dot stands where the click is.)
        if (sheet)
            o.on = s.click, o.u = s.clickU, o.v = s.clickV, o.away = Length(sheet->Point(s.clickU, s.clickV) - from);
    }
    if (s.click == On::kGame) {
        o.button = in.ms >= s.buttonFrom && (s.held || in.ms < s.buttonTo);
        // (Where the click is, every frame of it, the one its button goes up in too.)
        o.move = true, o.moveU = s.clickU, o.moveV = s.clickV;
        if (!s.held && in.ms >= s.buttonTo)
            s.click = On::kNothing;
    } else if (!s.held) {
        s.click = On::kNothing;
    }
    // The pointer goes with the line, put there every frame, by a still hand too: left alone the game carries it up and out of its window (seen on 2026-12-22,
    // the sitting install-a: some 62 pixels of the monitor a frame), so the top row lit whatever row the hand held still on, and a pull could land on a row
    // above the one meant: LOAD LAST CHECKPOINT for OPTIONS. A still hand's own tremor moves it nothing. Never while the stick has the row.
    if (s.click == On::kNothing && !s.rest && on == On::kGame && !o.move) {
        if (!s.haveLast || Between(way, s.lastWay) > 0.08f * kDeg)
            s.lastWay = way, s.lastU = hit.u, s.lastV = hit.v, s.haveLast = true;
        o.move = true, o.moveU = s.lastU, o.moveV = s.lastV;
    }
    return o;
}

// ---- What the line comes out of: the game blurs the hands away with everything behind its menu, so a small pointer lies in the hand, sharp, where it is ----
constexpr float kWandLong = 0.13f, kWandWide = 0.030f;  // metres
inline bool Wand(const Out& o, const Vec& eyes, Sheet& s) {
    Vec right = Cross(o.way, eyes - o.from);
    if (!o.line || Length(right) < 1e-3f)
        return false;
    right = Unit(right);
    s.turn = FromAxes(right, o.way, Cross(right, o.way));
    s.at = o.from, s.width = kWandWide, s.height = kWandLong;
    return true;
}

// ---- The line as it is drawn: thin, its flat side to the eyes, from a little before the hand to where it ends (its top there), and the dot on what it meets ----
constexpr float kLineWide = 0.007f, kLineFrom = 0.07f, kLineShort = 1.2f, kDotAcross = 0.026f;  // metres
inline bool Line(const Out& o, const Sheet& s, const Vec& eyes, Sheet& line, Sheet& dot) {
    const bool on = o.on != On::kNothing;
    const Vec to = on ? s.Point(o.u, o.v, 0.002f) : o.from + o.way * kLineShort;
    const Vec up = Unit(to - o.from), from = o.from + up * kLineFrom, middle = (from + to) * 0.5f;
    Vec right = Cross(up, eyes - middle);
    if (Length(right) < 1e-4f || Dot(to - from, up) < 0.02f)
        return false;
    right = Unit(right);
    line.turn = FromAxes(right, up, Cross(right, up));
    line.at = middle, line.width = kLineWide, line.height = Length(to - from);
    dot.turn = s.turn;
    dot.at = on ? s.Point(o.u, o.v, 0.004f) : to;
    dot.width = dot.height = kDotAcross * std::max(0.6f, Length(to - eyes) / kMenuAway);
    return true;
}

// ---- Whether the laser works yet: the game's menu stands in the room, or is given up on ----
// It has kStandMs of frames the headset (or a film) really got for that; not there by then, everything is as before the laser. Frames nobody gets (the
// headset on the desk, or asleep) count for nothing, and the ones after them start it afresh: a menu that came up before the headset was put on has its laser.
constexpr double kStandMs = 700.0, kStandFrame = 50.0;  // (a frame counts as this at the most: a stall is one frame)
struct Standing {
    double last = -1.0, waited = 0.0;
    bool gaveUp = false;
};
// True on the frame it is given up on.
inline bool Stand(Standing& s, double ms, bool shown, bool there) {
    const double since = s.last >= 0.0 && ms > s.last ? std::min(ms - s.last, kStandFrame) : 0.0;
    s.last = ms;
    if (!shown)
        s.waited = 0.0, s.gaveUp = false;
    else if (there)
        s.waited = 0.0;
    else
        s.waited += since;
    if (s.gaveUp || s.waited <= kStandMs)
        return false;
    return s.gaveUp = true;
}

// ---- The grips and what the hands hold, through a menu ----
// While one is up the grips read as they did when it came: nothing is let go of, taken or drawn. After it they go on so till the player's own hand agrees:
// a gun held stays held with the grip let go meanwhile, till it is squeezed again; a grip squeezed meanwhile takes nothing till it was let go.
struct Grips {
    bool up = false;
    bool kept[2] = {};
    float value[2] = {};
};
inline float KeepGrip(Grips& g, int hand, bool menu, bool wasMenu, float now) {
    const int h = hand ? 1 : 0;
    if (menu) {
        if (!wasMenu && !g.kept[h])
            g.value[h] = now;
        g.kept[h] = true;
        return g.value[h];
    }
    if (g.kept[h] && (now >= 0.6f) == (g.value[h] >= 0.6f) && (now >= 0.6f || now <= 0.4f))
        g.kept[h] = false;
    return g.kept[h] ? g.value[h] : now;
}

}  // namespace menulaser
