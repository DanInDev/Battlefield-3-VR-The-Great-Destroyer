#pragma once
// The solid world's words in weapon.txt (solid.h; docs/research/solid-world.md), each only where it starts its line (blanks before it allowed), so a line
// commented out never counts; a line taken away is its default again at the next read. Pure, header only: src/solidrun.cpp and tools/solidtest.cpp.
//   solidgun 0/1 [most] [rest]   the gun stops at walls (pushed at most so many metres, 0.22) and lies on floors, desks and cover (lifted at most so many,
//                                0.10, twice that once it lies there; 0 not at all)
//   solidhands 0/1 [most]        the free hands stop on walls, floors, desks and parked cars (0.50 at a wall they went into through its face; 0.25 at a
//                                top, twice that once laid on it)
//   solidsoldiers 0/1/2          with either of those on: soldiers stop them too (1, the default), bodies on the ground as well (2), or never (0)
//   solidfloor 0/1               with either of those on: the floor he's on carries the gun and the hands however deep, lying, crawling and all (1, the
//                                default); 0: a floor as any other top, a few centimetres and only while he's still
//   solidwalk 0/1                with solidgun on: the gun stays outside of what it meets while he walks, runs and turns too, pushed aside past an edge the barrel
//                                only crosses (1, the default; gunslide.h); 0: nothing holds it while he moves, and an edge lets it go at 22 cm
//   cornershots 0/1              shots round corners: started where the hand has reached, with a hip shot's scatter when it's blind
//   solidlog 0/1                 the rays asked and tallied once a second; alone, nothing moved
//   cornertest right up [all] [speed|both]
//                                a test: the shot's way in the gun's own data turned so many degrees off the aim ("all": in every place known); "speed":
//                                its speed's two sideways numbers instead, "both": the two together

#include <cmath>
#include <cstdio>
#include <cstring>

#include "solid.h"

namespace solidwords {

struct Words {
    solid::Switches on;
    bool test = false, everyPlace = false;
    bool turnWay = true, turnSpeed = false;  // which of the shot's numbers the test turns
    float yaw = 0.0f, pitch = 0.0f;  // degrees right and up of the aim
};

inline constexpr const char* kWords[] = {"solidgun", "solidhands", "cornershots", "solidlog", "cornertest", "solidsoldiers", "solidfloor", "solidwalk"};

// Which of them this line is (the line's end a newline, a CR or the text's), -1 none; rest: what follows it.
inline int WordOf(const char* line, const char** rest) {
    if (!line)
        return -1;
    while (*line == ' ' || *line == '\t')
        ++line;
    for (int i = 0; i < static_cast<int>(sizeof(kWords) / sizeof(kWords[0])); ++i) {
        const size_t n = std::strlen(kWords[i]);
        if (std::strncmp(line, kWords[i], n) == 0 && (line[n] == 0 || line[n] == ' ' || line[n] == '\t' || line[n] == '\r' || line[n] == '\n')) {
            if (rest)
                *rest = line + n;
            return i;
        }
    }
    return -1;
}

inline bool Taken(const char* line) {
    return WordOf(line, nullptr) >= 0;
}

inline Words Read(const char* text) {
    Words w;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        const char* rest = nullptr;
        const int which = WordOf(line, &rest);
        if (which >= 0) {
            char own[96] = {};  // (this line's alone: a number never read from the next)
            const size_t n = end ? static_cast<size_t>(end - rest) : std::strlen(rest);
            std::memcpy(own, rest, n < sizeof(own) - 1 ? n : sizeof(own) - 1);
            int on = 1;
            float a = -1.0f, b = -1.0f;
            if (which != 4)
                sscanf_s(own, "%d %f %f", &on, &a, &b);
            if (which == 0) {
                w.on.gun = on != 0;
                w.on.gunMost = a > 0.0f ? std::fmin(a, 0.40f) : solid::kGunMost;
                w.on.gunHeld = a > 0.0f ? w.on.gunMost : solid::kGunHeld;  // (a number is the limit everywhere; without one a wall has none)
                w.on.restMost = b >= 0.0f ? std::fmin(b, 0.15f) : solid::kRestMost;
            } else if (which == 1) {
                w.on.hands = on != 0;
                w.on.handMost = a > 0.0f ? std::fmin(a, 0.25f) : solid::kHandMost;
                w.on.handHeld = a > 0.0f ? std::fmin(a, 0.50f) : solid::kHandHeld;  // (without a number: no limit)
            } else if (which == 2) {
                w.on.corners = on != 0;
            } else if (which == 3) {
                w.on.log = on != 0;
            } else if (which == 5) {
                w.on.soldiers = on < 0 ? 0 : on > 2 ? 2 : on;
            } else if (which == 6) {
                w.on.floor = on != 0;
            } else if (which == 7) {
                w.on.walk = on != 0;
            } else if (sscanf_s(own, "%f %f", &w.yaw, &w.pitch) >= 1 && std::fabs(w.yaw) <= 180.0f && std::fabs(w.pitch) <= 89.0f) {
                w.test = true;
                w.everyPlace = std::strstr(own, "all") != nullptr;
                const bool both = std::strstr(own, "both") != nullptr;
                w.turnSpeed = both || std::strstr(own, "speed") != nullptr;
                w.turnWay = both || !w.turnSpeed;
            }
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace solidwords
