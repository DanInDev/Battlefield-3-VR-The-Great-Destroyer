#pragma once

// A made-up piece as src/ownmag.h's table has the game's (its sizes, its draws, its bones, its box), for the tests that need one whole on a computer
// without the game's files: mp7test (O1), ownmagtest (w1, w2), soundsmaketest (14). Triangles of any three of its vertices, the depth draw's the two
// colour draws' own; the same every time.

#include <cstdint>
#include <cstring>
#include <vector>

#include "../src/ownmag.h"

namespace ownmagmade {

inline void Make(const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices) {
    vertices.assign(part.vertexBytes, 0), indices.assign(part.indexBytes, 0);
    uint32_t seed = 7;
    const auto next = [&] { return seed = seed * 1664525u + 1013904223u, static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f; };
    const int colour[2] = {ownmag::kMagazine, ownmag::kRounds};
    const ownmag::Section& depth = part.section[ownmag::kDepth];
    // Its shape: as many places as the depth draw has vertices, shared out between the magazine and its rounds; a colour draw's vertices go round them.
    const uint32_t all = part.section[colour[0]].vertices + part.section[colour[1]].vertices, mags = depth.vertices * part.section[colour[0]].vertices / all;
    const uint32_t share[2] = {mags, depth.vertices - mags};
    const auto put = [&](const ownmag::Section& section, uint32_t v, const float* at, int bone) {
        uint8_t* to = vertices.data() + section.vertexOffset + static_cast<size_t>(v) * section.stride;
        for (int i = 0; i < 3; ++i)
            ownmag::PutHalf(at[i], to + i * 2);
        std::memset(to + 8, bone, 4);
        to[12] = 255;
    };
    uint32_t place = 0, index = 0;
    for (int which = 0; which < 2; ++which) {
        const ownmag::Section& section = part.section[colour[which]];
        std::vector<float> at;
        for (uint32_t v = 0; v < share[which] * 3; ++v) {
            const int i = static_cast<int>(v % 3);
            at.push_back(part.boxMin[i] + (part.boxMax[i] - part.boxMin[i]) * (0.05f + 0.9f * next()));
        }
        for (uint32_t v = 0; v < section.vertices; ++v)
            put(section, v, at.data() + (v % share[which]) * 3, which ? part.roundsBone[colour[which]] : part.magBone[colour[which]]);
        for (uint32_t v = 0; v < share[which]; ++v)
            put(depth, place + v, at.data() + v * 3, which ? part.roundsBone[ownmag::kDepth] : part.magBone[ownmag::kDepth]);
        for (uint32_t k = 0; k < section.count; ++k) {
            const uint16_t v = static_cast<uint16_t>(static_cast<uint32_t>(next() * 65535.0f) % section.vertices), d = static_cast<uint16_t>(place + v % share[which]);
            std::memcpy(indices.data() + (static_cast<size_t>(section.start) + k) * 2, &v, 2);
            std::memcpy(indices.data() + (static_cast<size_t>(depth.start) + index++) * 2, &d, 2);
        }
        place += share[which];
    }
}

}  // namespace ownmagmade
