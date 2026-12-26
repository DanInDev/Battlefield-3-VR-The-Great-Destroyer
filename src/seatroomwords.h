#pragma once
// weapon.txt's words of the seats' rooms (src/seatroom.h), read out of the whole text before its reader goes line by line, as jethands.h's are:
//   "seatroom 1" (the default, no line needed): the head's move in a seat goes as far as the vehicle's own mesh leaves room, never through its glass or metal;
//   "seatroom 0": as before it (the jet's 20 cm one to one and up to 30 whatever is there; the other seats' own).
//   "seatroomlog 1": a line a second in a seat with a room: where the head is, what was let through, how near the glass the eyes are.

#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace seatroom {

struct Words {
    bool on = true;
    bool log = false;
};
inline Words TakeLines(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        bool own = false;
        for (const bool log : {false, true})
            if (const char* at = weaponwords::WordAt(line, log ? "seatroomlog" : "seatroom")) {
                int v = 1;
                std::sscanf(at + (log ? 11 : 8), "%d", &v);
                (log ? w.log : w.on) = v != 0;
                own = true;
            }
        if (own)
            std::memset(line, ' ', n);
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace seatroom
