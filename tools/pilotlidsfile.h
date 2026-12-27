// The points of the lids of the pilot's open rings for the tests, whole: src/jetwholelids.h holds only which of her suit's and sleeves' vertices they are; those vertices come from a local file
// (build\survey\pilotlids.bin, written by tools/ant/pilotlids.py from her mesh; build\ is never tracked). Not there: Missing, and what needs them is skipped.
#pragma once

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/jetwhole.h"
#include "palmskinfile.h"

namespace pilotlidsfile {

struct Loaded {
    std::vector<std::vector<uint8_t>> cloth;  // the suit's and the sleeves' first vertices, 48 bytes each
    uint32_t point[jetwhole::kLidPoints][12] = {};
    bool have = false;
};
// The lids' points as the card puts them together (src/jetwholefill.h).
inline const Loaded& Get() {
    static const Loaded s_all = [] {
        Loaded l;
        l.have = palmskinfile::Pieces(palmskinfile::Read("pilotlids.bin"), "PSL1", 2, l.cloth);
        for (int i = 0; l.have && i < jetwhole::kLidPoints; ++i) {
            const std::vector<uint8_t>& of = l.cloth[jetwhole::RingOf(i).section];
            const size_t at = jetwhole::kLidPoint[i].at * size_t{jetwhole::kPointStride};
            if (at + jetwhole::kPointStride > of.size()) {
                l.have = false;
                break;
            }
            const jetwhole::LidOver over = jetwhole::OverOf(i);
            std::memcpy(l.point[i], &of[at], jetwhole::kPointStride);
            std::memcpy(reinterpret_cast<uint8_t*>(l.point[i]) + jetwhole::kOverAt, &over, sizeof(over));
        }
        return l;
    }();
    return s_all;
}
inline bool Missing(const char* test) {
    const bool have = Get().have;
    if (!have)
        std::printf("%s: SKIPPED what needs the points of her lids: no build\\survey\\pilotlids.bin here (tools\\ant\\pilotlids.py writes it from her mesh)\n", test);
    return !have;
}

}  // namespace pilotlidsfile
