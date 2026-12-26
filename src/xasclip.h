#pragma once

// A sound of the game's decoded and a clip cut out of it, as tools/gamesounds.cpp does both (its xasFrame, decodeSegment, toMono, slice, cutClip,
// wavBytes): the arithmetic is that code's, line for line (whole numbers in the decoding, doubles in the cut, in the same order), so a clip comes out bit
// for bit the same. Added here: every length asked before it's read, a limit on a sound's length, no exception. tools/soundsinsidetest.cpp holds the two
// against each other. Pure.
//
// A segment is a row of blocks: id in the top byte and the size in the other three of a big-endian word. 0x48 the head, 0x44 data (a big-endian sample
// count, then the frames), 0x45 the end. The one codec the game's weapons use is EA-XAS version 1: per channel a 76-byte frame of 128 samples in four
// groups of 32; a group's head holds its first two samples outright.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "gamefiles.h"

namespace xasclip {

constexpr size_t kMostSamples = 48000u * 60u;  // a minute of one sound (the longest the mod cuts from: 7.2 s)
constexpr int kMostSegments = 16;
constexpr double kFadeInMs = 3.0, kFadeOutMs = 20.0;

struct Sound {
    int channels = 0, rate = 0;
    std::vector<int16_t> pcm;  // interleaved
};

inline void Frame(const uint8_t* f, int16_t* out) {
    static const int coef[4][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}};  // in 64ths
    int n = 0;
    for (int g = 0; g < 4; ++g) {
        const uint32_t head = gamefiles::Le32(f + g * 4);
        const int idx = head & 15;
        const int c1 = idx <= 3 ? coef[idx][0] : 0, c2 = idx <= 3 ? coef[idx][1] : 0;
        const int shift = (head >> 16) & 15;
        int hist2 = int16_t(head & 0xFFF0), hist1 = int16_t((head >> 16) & 0xFFF0);
        out[n++] = int16_t(hist2);
        out[n++] = int16_t(hist1);
        for (int r = 0; r < 15; ++r) {
            const uint8_t b = f[16 + r * 4 + g];
            for (int i = 0; i < 2; ++i) {
                const int nibble = i == 0 ? b >> 4 : b & 15;
                const int residual = int(int16_t(uint16_t(nibble << 12))) >> shift;
                int v = (residual * 64 + hist1 * c1 + hist2 * c2) / 64;
                if (v > 32767)
                    v = 32767;
                else if (v < -32768)
                    v = -32768;
                out[n++] = int16_t(v);
                hist2 = hist1;
                hist1 = v;
            }
        }
    }
}

// One segment from that byte of the chunk on, added to the sound. "" when it's whole; else what's wrong.
inline std::string Segment(const std::vector<uint8_t>& c, size_t at, Sound& d) {
    size_t ch = 0;
    uint64_t out = 0, declared = 0;
    for (;;) {
        if (at > c.size() || c.size() - at < 4)
            return "no end block";
        const uint8_t id = c[at];
        const uint32_t size = gamefiles::Be32(&c[at]) & 0xFFFFFF;
        if (size < 4 || size > c.size() - at)
            return "a block that doesn't fit";
        if (id == 0x48) {
            if (size < 12)
                return "a short head";
            const uint32_t w1 = gamefiles::Be32(&c[at + 4]), w2 = gamefiles::Be32(&c[at + 8]);
            const int version = int(w1 >> 28), codec = int((w1 >> 24) & 15), channels = int((w1 >> 18) & 63) + 1, rate = int(w1 & 0x3FFFF), type = int(w2 >> 30);
            if (version != 1 || codec != 4 || type != 1)
                return "another kind of sound (version " + std::to_string(version) + ", codec " + std::to_string(codec) + ", type " + std::to_string(type) + ")";
            if (channels > 2 || rate <= 0)
                return "a sound of " + std::to_string(channels) + " channels";
            if (d.channels && (d.channels != channels || d.rate != rate))
                return "segments of different formats";
            d.channels = channels;
            d.rate = rate;
            declared = w2 & 0x1FFFFFFF;
            ch = size_t(channels);
        } else if (id == 0x44) {
            if (!ch)
                return "data before the head";
            if (size < 8)
                return "a short data block";
            const uint32_t samples = gamefiles::Be32(&c[at + 4]);
            const size_t frameBytes = 76 * ch, frames = (size_t(samples) + 127) / 128;
            if (samples > kMostSamples || frames > (size_t(size) - 8) / frameBytes)
                return "a data block shorter than its samples";
            const size_t base = d.pcm.size();
            if (base / ch + samples > kMostSamples)
                return "a sound longer than a minute";
            d.pcm.resize(base + size_t(samples) * ch);
            int16_t tmp[128];
            for (size_t f = 0; f < frames; ++f) {
                const int take = int(std::min<size_t>(128, size_t(samples) - f * 128));
                for (size_t k = 0; k < ch; ++k) {
                    Frame(&c[at + 8 + f * frameBytes + k * 76], tmp);
                    for (int i = 0; i < take; ++i)
                        d.pcm[base + (f * 128 + size_t(i)) * ch + k] = tmp[i];
                }
            }
            out += samples;
        } else if (id == 0x45) {
            break;
        } else {
            return "a block of an unknown kind (" + std::to_string(id) + ")";
        }
        at += size;
    }
    return out == declared ? "" : "it holds " + std::to_string(out) + " samples, its head says " + std::to_string(declared);
}

inline std::vector<double> ToMono(const Sound& d) {
    const size_t ch = size_t(std::max(1, d.channels));
    std::vector<double> m(d.pcm.size() / ch);
    for (size_t i = 0; i < m.size(); ++i) {
        double s = 0;
        for (size_t c = 0; c < ch; ++c)
            s += d.pcm[i * ch + c];
        m[i] = s / double(ch);
    }
    return m;
}

inline std::vector<double> Slice(const std::vector<double>& v, double from, double to, int rate) {
    const size_t a = std::min(v.size(), size_t(std::llround(std::max(0.0, from) * rate))), b = std::min(v.size(), size_t(std::llround(std::max(0.0, to) * rate)));
    return std::vector<double>(v.begin() + std::ptrdiff_t(a), v.begin() + std::ptrdiff_t(std::max(a, b)));
}

// The clip's own samples: its stretch of the wave, its pitch, its gain and its fades, in 16 bits at 48 kHz.
inline std::vector<int16_t> Cut(const std::vector<double>& wave, double from, double to, double pitch, double gainDb) {
    std::vector<double> v = Slice(wave, from, to, 48000);
    if (pitch > 0.0 && pitch != 1.0 && v.size() > 1) {  // played slower (or faster), as the game's graph plays it: resampled, straight lines between samples
        std::vector<double> r(size_t(double(v.size()) / pitch));
        for (size_t i = 0; i < r.size(); ++i) {
            const double at = double(i) * pitch;
            const size_t k = std::min(size_t(at), v.size() - 2);
            const double f = at - double(k);
            r[i] = v[k] * (1.0 - f) + v[k + 1] * f;
        }
        v = std::move(r);
    }
    const double g = std::pow(10.0, gainDb / 20.0);
    const size_t in = size_t(48.0 * kFadeInMs), out = size_t(48.0 * kFadeOutMs);
    for (size_t i = 0; i < v.size(); ++i) {
        double f = g;
        if (i < in)
            f *= std::sin(1.5707963 * double(i) / double(in));
        if (i + out > v.size())
            f *= std::sin(1.5707963 * double(v.size() - 1 - i) / double(out));
        v[i] *= f;
    }
    std::vector<int16_t> pcm(v.size());
    for (size_t i = 0; i < v.size(); ++i)
        pcm[i] = int16_t(std::clamp(std::lround(v[i]), -32768L, 32767L));
    return pcm;
}

// A 16-bit PCM wave file's 44 bytes of head for so many bytes of one channel at 48 kHz.
constexpr size_t kWavHead = 44;
inline void WavHead(uint32_t bytes, uint8_t* head) {
    const uint32_t riff = 36 + bytes, fmtSize = 16, rate = 48000, perSec = rate * 2;
    const uint16_t tag = 1, channels = 1, align = 2, bits = 16;
    uint8_t* o = head;
    const auto put = [&](const void* v, size_t n) { std::memcpy(o, v, n), o += n; };
    put("RIFF", 4), put(&riff, 4), put("WAVE", 4);
    put("fmt ", 4), put(&fmtSize, 4), put(&tag, 2), put(&channels, 2), put(&rate, 4), put(&perSec, 4), put(&align, 2), put(&bits, 2);
    put("data", 4), put(&bytes, 4);
}

}  // namespace xasclip
