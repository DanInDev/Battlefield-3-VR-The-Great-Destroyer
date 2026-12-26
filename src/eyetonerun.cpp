#include "eyetonerun.h"

#include <windows.h>

#include <atomic>
#include <cstring>
#include <mutex>

#include "eyetone.h"
#include "log.h"
#include "shaders.h"

namespace eyetonerun {
namespace {

std::atomic<bool> g_on{eyetone::kOnByDefault};  // either of the two

std::mutex g_mutex;  // the rest
eyetone::Words g_words;
eyetone::Eyes g_eyes;
// Since the last line.
uint32_t g_pairs = 0, g_exposures = 0, g_grains = 0;
float g_most = 0.0f;
ULONGLONG g_since = 0;
bool g_saidExposure = false, g_saidGrain = false;

}  // namespace

void ReadWords(const char* text) {
    const eyetone::Words w = eyetone::Read(text);
    std::lock_guard lock(g_mutex);
    if (w.exposure == g_words.exposure && w.grain == g_words.grain)
        return;
    g_words = w;
    g_eyes = {};
    g_pairs = g_exposures = g_grains = 0;
    g_most = 0.0f;
    g_since = GetTickCount64();
    g_saidExposure = g_saidGrain = false;
    g_on.store(w.exposure || w.grain, std::memory_order_relaxed);
    Log("Eye tone: the eyes' exposure %s, their film grain %s (weapon.txt eyefx, eyeexposure, eyegrain)", w.exposure ? "made alike" : "as the game has each",
        w.grain ? "made alike" : "as the game has each");
}

bool Taken(const char* line) {
    return eyetone::WordOf(line, nullptr) >= 0;
}

bool On() {
    return g_on.load(std::memory_order_relaxed);
}

void Draw(ID3D11PixelShader* ps, int eye, uint8_t* bytes, uint32_t size) {
    if (!g_on.load(std::memory_order_relaxed) || !bytes || size < eyetone::kBytes || (eye != 0 && eye != 1))
        return;
    eyetone::Tone t;
    std::memcpy(t.scale, bytes + eyetone::kScaleAt, sizeof(t.scale));
    std::memcpy(t.grain, bytes + eyetone::kGrainAt, sizeof(t.grain));
    std::lock_guard lock(g_mutex);
    const int changed = eyetone::Next(g_eyes, eye, g_words, t);
    if (changed & eyetone::kExposure)
        std::memcpy(bytes + eyetone::kScaleAt, t.scale, sizeof(t.scale));
    if (changed & eyetone::kGrain)
        std::memcpy(bytes + eyetone::kGrainAt, t.grain, sizeof(t.grain));
    if (eye == 0 || !g_eyes.pair)
        return;
    // The frame's pair is whole: counted, the first of each kind said, then one line every 30 s at most.
    const eyetone::Tone &l = g_eyes.raw[0], &r = g_eyes.raw[1];
    const float apart = eyetone::Apart(l, r);
    ++g_pairs;
    g_exposures += (changed & eyetone::kExposure) != 0;
    g_grains += (changed & eyetone::kGrain) != 0;
    if (apart > g_most)
        g_most = apart;
    if (apart > 0.01f && g_words.exposure && !g_saidExposure) {
        g_saidExposure = true;
        Log("Eye tone: the eyes' exposure %.1f%% apart (left %.5f, right %.5f): drawn with %.5f and %.5f", 100.0f * apart, l.scale[0], r.scale[0], g_eyes.drawn[0],
            g_eyes.drawn[1]);
    }
    if ((changed & eyetone::kGrain) && !g_saidGrain) {
        g_saidGrain = true;
        const uint64_t checksum = shaders::ChecksumOf(ps);
        Log("Eye tone: the right eye's film grain %.4f %.4f %.4f %.4f drawn as the left's %.4f %.4f %.4f %.4f (tone map %016llx, which %s the grain)", r.grain[0],
            r.grain[1], r.grain[2], r.grain[3], l.grain[0], l.grain[1], l.grain[2], l.grain[3], static_cast<unsigned long long>(checksum),
            eyetone::ReadsGrain(checksum) ? "reads" : "doesn't read");
    }
    const ULONGLONG now = GetTickCount64();
    if (now - g_since < 30000)
        return;
    g_since = now;
    if (g_exposures || g_grains)
        Log("Eye tone: the last 30 s: %u frames of both eyes; the exposure made alike in %u (at most %.1f%% apart; the last left %.5f, right %.5f, drawn with "
            "%.5f and %.5f), the grain in %u",
            g_pairs, g_exposures, 100.0f * g_most, l.scale[0], r.scale[0], g_eyes.drawn[0], g_eyes.drawn[1], g_grains);
    g_pairs = g_exposures = g_grains = 0;
    g_most = 0.0f;
}

}  // namespace eyetonerun
