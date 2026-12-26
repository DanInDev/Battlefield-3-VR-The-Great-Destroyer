#pragma once
// The thermal picture in a night scope's glass (Night Shift's M40A5, Kaffarov's M82A3, the IRNV sight on dropped guns): warm men bright on a dark,
// readable world, only inside the glass. weapon.txt:
//   "thermal N"       0 off, 1 the glass's picture brightened, 2 the real look (so with no line, kBuiltIn, and with "thermal" alone). Only in a sight
//                     that is a thermal one by its mesh (irnvsight.h), so any gun with it gets it.
//   "thermalforce 1"  a test: every magnified scope's glass is taken for a thermal one (the M416's ACOG tries it on any level).
//   "thermalgain G"   the glass's light scaled (0.1 to 10, 1).
//   "thermalcolor N"  0 the game's own colours (its flir table: orange men on dark green), 1 white men on dark grey.
//   "thermalfog 1"    the game's own green thermal fog in the look 2 (0: no fog, a man at 100 m as warm as one at 20).
//   "thermallog 1"    once a second what it does, with the numbers.
//   "thermaleyes N"   1 (without a line) the eyes' own picture kept plain while the game zooms this sight (its zoom turns the whole view thermal); 0 the game's.
// Each only where it starts its line.
//
// How it works (docs/research/thermal.md has what was read where). The game's thermal environment
// (FX/VisualEnviroments/NightVision/IR_Enhanched_NightVision) is flat dim light, a shader parameter "FLIRData" by which the soldiers' own shaders turn
// their colour to a magenta no material has (red and blue 3.3 times, green none: the heat key), and a colour table that turns magenta to hot and all else
// to a dark ramp. The scope's own picture is drawn by the second renderer (scopeview.h), whose view holds a copy of the environment, made afresh each
// dispatch: Apply writes that light and that key into that copy alone, so the eyes' pictures never see it. The lens shader (gunshaders.h's kScopeZoom,
// built with kHlsl before it) then does the table's work: Tone, Look, InverseTone, and the eye's own exposure taken out, so that after the eye's tone map
// the glass is as bright by day as by night. Look 1 touches nothing of the game's: the same picture the scope shows today, its light raised.
//
// Pure, header only: no Direct3D, no game, no log. src/thermalview.cpp runs it live, tools/thermaltest.cpp runs every rule and the HLSL against its C++.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "scopegov.h"
#include "weaponwords.h"

namespace thermallook {

// The look with no "thermal" line (0 would be off): Night Shift was played with 2, and its glass looked at closely in both eyes (docs/research/thermal.md).
inline constexpr int kBuiltIn = 2;
// Whether it's on, as weapon.txt was last read (thermalview.cpp's ReadWords): the night sight's row on dropped guns is then on too (kaffarovwords.h).
inline std::atomic<bool> g_on{kBuiltIn > 0};

// ---- The words ----
struct Words {
    int look = kBuiltIn;
    float gain = 1.0f;
    bool force = false;
    int color = 0;
    bool fog = false;
    bool log = false;
    bool eyes = true;  // (never over the whole view; nothing of it with the look off)
};
inline bool operator==(const Words& a, const Words& b) {
    return a.look == b.look && a.gain == b.gain && a.force == b.force && a.color == b.color && a.fog == b.fog && a.log == b.log && a.eyes == b.eyes;
}
inline constexpr const char* kWords[] = {"thermal", "thermalgain", "thermalforce", "thermalcolor", "thermalfog", "thermallog", "thermaleyes"};

// What follows this word where it starts the line (its blanks aside) and stands alone; else null. Never further in: a remark on another word's line
// ("standin 0 (for the thermal test)") neither switches the look on nor takes that line from its own word.
inline const char* After(const char* line, const char* word) {
    while (line && (*line == ' ' || *line == '\t'))
        ++line;
    return line && weaponwords::WordAt(line, word) == line ? line + std::strlen(word) : nullptr;
}

// Whether this line of weapon.txt is one of these: the reader's chain passes it over, so no number of it is taken for the M416's bones at the chain's end.
inline bool TakesLine(const char* line) {
    for (const char* word : kWords)
        if (After(line, word))
            return true;
    return false;
}

// The number after a word, or without one the value the word alone has.
inline float NumberAfter(const char* at, float alone) {
    char* end = nullptr;
    const float v = std::strtof(at, &end);
    return end != at && std::isfinite(v) ? v : alone;
}
inline int Clamped(float v, int low, int high) { return v <= low ? low : v >= high ? high : static_cast<int>(v); }

// The words in weapon.txt's text, all of it that's handed in, line by line; the last line of a word wins; a word with no line is the built-in (a line taken
// away: the built-in again at the next read).
inline Words WordsIn(const char* text) {
    Words w;
    while (text && *text) {
        while (*text == ' ' || *text == '\t')
            ++text;
        const size_t whole = std::strcspn(text, "\n");
        char line[64];  // (the line's start: a word and its number; a number is never read from the next line)
        const size_t n = whole < sizeof(line) - 1 ? whole : sizeof(line) - 1;
        std::memcpy(line, text, n);
        line[n] = 0;
        text += whole + (text[whole] == '\n');
        if (const char* at = After(line, "thermal"))
            w.look = Clamped(NumberAfter(at, 2.0f), 0, 2);
        else if (at = After(line, "thermalgain"); at)
            w.gain = std::fmin(std::fmax(NumberAfter(at, 1.0f), 0.1f), 10.0f);
        else if (at = After(line, "thermalforce"); at)
            w.force = Clamped(NumberAfter(at, 1.0f), 0, 1) != 0;
        else if (at = After(line, "thermalcolor"); at)
            w.color = Clamped(NumberAfter(at, 1.0f), 0, 1);
        else if (at = After(line, "thermalfog"); at)
            w.fog = Clamped(NumberAfter(at, 1.0f), 0, 1) != 0;
        else if (at = After(line, "thermallog"); at)
            w.log = Clamped(NumberAfter(at, 1.0f), 0, 1) != 0;
        else if (at = After(line, "thermaleyes"); at)
            w.eyes = Clamped(NumberAfter(at, 1.0f), 0, 1) != 0;
    }
    return w;
}

inline bool Within(uint32_t now, uint32_t when, uint32_t ms) { return when != 0 && now - when <= ms; }  // (when 0: never)

// ---- Which look a glass has now, "thermal 2" asked ----
// The scope's own picture, lit for the look, is there only while its lens is big and straight enough before the eye (scopegov.h's StepView), a few frames
// after it comes so, and not in a frame left out. Meanwhile the glass has look 2's colours on the picture there is (Given::lit): a dark screen with nothing
// warm in it yet, never look 1's bright one between two dark ones. Look 1 where look 2 can't be: refused, or its picture due and not come for kWaitMs (the
// view through scopes off, held back for the frame rate, no room for it), and then till one comes or the glass is raised anew.
struct Wait {
    uint32_t since = 0, asked = 0;  // due and without since, and last looked into at all (0: not)
    bool over = false;              // waited long enough
};
inline constexpr uint32_t kWaitMs = 500, kApartMs = 300;
// Whether a lens has a picture of its own coming: StepView's own tests for turning on.
inline bool Due(bool magnified, float radius, float off, float focal) {
    return magnified && radius >= 80.0f && scopegov::LensOnLine(off, radius, focal) && scopegov::LensSane(radius, focal, -1.0f);
}
inline int LookNow(Wait& w, bool lit, bool refused, bool due, uint32_t now) {
    if (lit || !Within(now, w.asked, kApartMs))
        w = Wait{};
    w.asked = now;
    if (lit || refused)
        return lit ? 2 : 1;
    if (!due)
        w.since = 0;
    else if (!w.since)
        w.since = now;
    else if (now - w.since > kWaitMs)
        w.over = true;
    return w.over ? 1 : 2;
}

// ---- The look's numbers ----
inline constexpr float kSceneExposure = 5.0f;  // look 2: its flat light seen by the thermal environment's own MaxExposure
inline constexpr float kBrighter = 3.0f;       // look 1: the scene seen by this many times the eye's exposure
inline constexpr float kUnlit = 1.0f;          // ... and look 2 on a picture not lit for it
inline constexpr float kNoExposure = 5.0f;     // the eye's exposure while nothing says it
inline constexpr float kLeastExposure = 0.05f, kMostExposure = 64.0f;
inline float SaneExposure(float e) { return std::isfinite(e) ? std::fmin(std::fmax(e, kLeastExposure), kMostExposure) : kNoExposure; }

// What the lens shader is given, in two of its constants' unused parts (scopezoom.cpp's Constants: sharpen.yzw, marksAt.zw).
//   sharpen[1]  the look (1 or 2; under 0: no heat key in the picture)   sharpen[2]  the scene's exposure
//   sharpen[3]  the light put back for the eye: gain / its exposure
//   marksAt[2]  the eye's tone map method  marksAt[3]  the colours (thermalcolor)
struct Given {
    int look = 1;
    bool lit = true;   // the picture was drawn in the look's own light (look 2's; false: in the level's, the scope's own not there yet)
    bool heat = true;  // the picture may hold the heat key. False: nothing of it is taken for warm (a wall in a purple lamp's light has red and blue over green too)
    float eyeExposure = kNoExposure;
    int method = 3;  // FilmicNeutral
    int color = 0;
    float gain = 1.0f;
};
inline void Fill(const Given& g, float* sharpen, float* marksAt) {
    const float eye = SaneExposure(g.eyeExposure);
    sharpen[1] = static_cast<float>(g.heat ? g.look : -g.look);
    sharpen[2] = g.look != 2 ? kBrighter * eye : g.lit ? kSceneExposure : kUnlit * eye;
    sharpen[3] = g.gain / eye;
    marksAt[2] = static_cast<float>(g.method);
    marksAt[3] = static_cast<float>(g.color);
}

// ---- The shader's sums, in C++ (kHlsl below says the same; tools/thermaltest.cpp holds one to the other) ----
inline float Saturate(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }  // (not a number: 0)
inline float Step(float a, float b, float x) {
    const float t = Saturate((x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
// The game's FilmicNeutral (tone map method 3): light times exposure to the picture's own coding.
inline float Tone(float x) {
    const float f = (0.985521f * x) * (0.985521f * x + 0.058662f) / ((0.774597f * x + 1.242710f) * (0.774597f * x + 0.048281f));
    return std::sqrt(Saturate(f));
}
// The light times exposure an eye's tone map shows as T: FilmicNeutral (3), Filmic (2: x' = max(0, x - 0.004), x'(6.2x' + 0.5) / (x'(6.2x' + 1.7) + 0.06)),
// any other a plain square.
inline float InverseTone(float T, int method) {
    if (method == 3) {
        const float t = std::fmin(Saturate(T), 0.98f), s = t * t;
        const float a = 0.971252f - 0.600001f * s, b = 0.057813f - 0.999998f * s, c = -0.0599993f * s;
        return (-b + std::sqrt(std::fmax(b * b - 4.0f * a * c, 0.0f))) / (2.0f * a);
    }
    if (method == 2) {
        const float t = std::fmin(Saturate(T), 0.92f);
        const float a = 6.2f - 6.2f * t, b = 0.5f - 1.7f * t, c = -0.06f * t;
        return (-b + std::sqrt(std::fmax(b * b - 4.0f * a * c, 0.0f))) / (2.0f * a) + 0.004f;
    }
    const float t = Saturate(T);
    return t * t;
}
inline float Luma(const float* c) { return 0.29f * c[0] + 0.61f * c[1] + 0.10f * c[2]; }
// How warm a toned colour is, 0 to 1: the heat key's magenta, red and blue both over green (a red wall has no blue, a blue one no red).
inline float Heat(const float* e) { return Step(0.03f, 0.085f, std::fmin(e[0], e[2]) - e[1]); }
// The picture's own coding of what the glass shows: the cold world on a dark ramp (look 2: the game's flir table's, fitted; look 1: as it is, only
// brighter), lamps and fires toward a warm white by their light, men hot (heat: where the key may be). seen: the light times the scene's exposure; e: that toned.
inline void Look(const float* e, const float* seen, int look, int color, float* out, bool heat = true) {
    const float y = Luma(e);
    float cold[3] = {0.071f + 0.157f * y, 0.090f + 0.506f * Step(-0.02f, 0.98f, y), 0.067f + 0.223f * Step(-0.25f, 0.9f, y)};
    if (color == 1)
        cold[0] = cold[1] = cold[2] = Luma(cold);
    if (look != 2)
        for (int i = 0; i < 3; ++i)
            cold[i] = e[i];
    const float hot[3] = {color == 1 ? 0.95f : 0.988f, color == 1 ? 0.95f : 0.573f, color == 1 ? 0.92f : 0.184f};
    const float lamp[3] = {1.0f, 0.95f, 0.8f};
    const float k = Step(1.5f, 4.0f, Luma(seen)), h = heat ? Heat(e) : 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float world = cold[i] + (lamp[i] - cold[i]) * k;
        out[i] = world + (hot[i] - world) * h;
    }
}
// The whole of it, as the shader's Thermal: the picture's light to the light the glass gives the eye.
inline void Thermal(const float* light, const float* sharpen, const float* marksZW, float* out) {
    float seen[3], e[3], shown[3];
    for (int i = 0; i < 3; ++i) {
        const float c = light[i] > 0.0f ? std::fmin(light[i], 10000.0f) : 0.0f;  // (not a number: 0)
        seen[i] = c * sharpen[2];
        e[i] = Tone(seen[i]);
    }
    Look(e, seen, static_cast<int>(std::fabs(sharpen[1]) + 0.5f), static_cast<int>(marksZW[1] + 0.5f), shown, sharpen[1] > 0.0f);
    for (int i = 0; i < 3; ++i)
        out[i] = InverseTone(shown[i], static_cast<int>(marksZW[0] + 0.5f)) * sharpen[3];
}

// The same for the lens shader: put before gunshaders.h's kScopeZoom, which calls Thermal where THERMAL is defined (its constants come after this text, so
// they are handed in).
inline constexpr char kHlsl[] = R"(
float3 ThermalTone(float3 x) {
    const float3 f = (0.985521 * x) * (0.985521 * x + 0.058662) / ((0.774597 * x + 1.242710) * (0.774597 * x + 0.048281));
    return sqrt(saturate(f));
}
float3 ThermalInverse(float3 shown, float method) {
    if (method > 2.5) {
        const float3 t = min(saturate(shown), 0.98), s = t * t;
        const float3 a = 0.971252 - 0.600001 * s, b = 0.057813 - 0.999998 * s, c = -0.0599993 * s;
        return (-b + sqrt(max(b * b - 4.0 * a * c, 0.0))) / (2.0 * a);
    }
    if (method > 1.5) {
        const float3 t = min(saturate(shown), 0.92);
        const float3 a = 6.2 - 6.2 * t, b = 0.5 - 1.7 * t, c = -0.06 * t;
        return (-b + sqrt(max(b * b - 4.0 * a * c, 0.0))) / (2.0 * a) + 0.004;
    }
    return saturate(shown) * saturate(shown);
}
float ThermalLuma(float3 c) {
    return dot(c, float3(0.29, 0.61, 0.10));
}
// given: y the look (under 0: no heat key), z the scene's exposure, w the light put back for the eye; eyes: x its tone map's method, y the colours.
float3 Thermal(float3 light, float4 given, float2 eyes) {
    const float3 seen = min(max(light, 0.0), 10000.0) * given.z;
    const float3 e = ThermalTone(seen);
    const float y = ThermalLuma(e);
    float3 cold = float3(0.071 + 0.157 * y, 0.090 + 0.506 * smoothstep(-0.02, 0.98, y), 0.067 + 0.223 * smoothstep(-0.25, 0.9, y));
    float3 hot = float3(0.988, 0.573, 0.184);
    if (eyes.y > 0.5) {
        cold = ThermalLuma(cold).xxx;
        hot = float3(0.95, 0.95, 0.92);
    }
    if (abs(given.y) < 1.5)
        cold = e;
    const float3 world = lerp(cold, float3(1.0, 0.95, 0.8), smoothstep(1.5, 4.0, ThermalLuma(seen)));
    const float3 shown = lerp(world, hot, given.y > 0.0 ? smoothstep(0.03, 0.085, min(e.r, e.b) - e.g) : 0.0);
    return ThermalInverse(shown, eyes.x) * given.w;
}
)";

// ---- The environment a view holds (offsets from the state's start, itself at kStateAt in the view) ----
// A copy the world renderer makes of the blended environment for each of its views, on every dispatch, before the view's setup reads it.
inline constexpr uint32_t kStateAt = 0x1F2F0;
inline constexpr uint32_t kSunColor = 0x00, kSkyColor = 0x20, kGroundColor = 0x30;  // three floats each (the fourth isn't ours)
inline constexpr uint32_t kSunUp = 0x40, kSunAround = 0x44;                         // degrees: over the ground, round it
inline constexpr uint32_t kSkyAngle = 0x4C, kSunShine = 0x50, kShadowHeight = 0x58;  // SkyLightAngleFactor, SunSpecularScale, SunShadowHeightScale
inline constexpr uint32_t kLightOn = 0x7C;                                          // a byte: the outdoor light on
inline constexpr uint32_t kToneMethod = 0x114, kMaxExposure = 0x124;
inline constexpr uint32_t kFogCurve = 0x250, kFogColorCurve = 0x260, kFogColor = 0x270;
inline constexpr uint32_t kFogColorStart = 0x280, kFogEnd = 0x28C, kFogStart = 0x294, kFogColorEnd = 0x29C;
inline constexpr uint32_t kFogBytes = 0x2B4;                                        // four of them; the second: the fog on
inline constexpr uint32_t kParams = 0x660, kParamStride = 0x20, kParamName = 0x10;  // the shader parameters: a value (four floats), its name's pointer
inline constexpr uint32_t kParamCount = 0x91C, kMostParams = 16;
inline constexpr uint32_t kStateSize = 0x9E0;  // at least this much of it is the view's
inline constexpr char kFlirName[] = "FLIRData";

template <class T>
inline T At(const uint8_t* state, uint32_t offset) {
    T v;
    std::memcpy(&v, state + offset, sizeof(v));
    return v;
}
template <class T>
inline void Put(uint8_t* state, uint32_t offset, T v) {
    std::memcpy(state + offset, &v, sizeof(v));
}
inline int ToneMethod(const uint8_t* state) { return At<int32_t>(state, kToneMethod); }
inline float MaxExposure(const uint8_t* state) { return At<float>(state, kMaxExposure); }

// A name in the game's memory read into out (at most size - 1 characters and a 0); false when it can't be read.
using ReadName = bool (*)(const char* from, char* out, size_t size);

inline bool SameName(const char* a, const char* b) {
    const auto low = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
    for (; *a && *b; ++a, ++b)
        if (low(*a) != low(*b))
            return false;
    return *a == *b;
}

struct Written {
    int entry = -1;    // FLIRData's place among the parameters
    uint32_t count = 0;  // how many there are now
    bool added = false;
};

// The thermal environment's light and heat key written into a view's own copy: all of it checked first, and nothing written if anything isn't as it was
// measured (why: what). gameFog: the game's own thermal fog too, else no fog.
inline bool Apply(uint8_t* state, bool gameFog, ReadName read, const char*& why, Written& w) {
    why = nullptr;
    w = Written{};
    const auto isFlag = [&](uint32_t at) { return state[at] <= 1; };
    const auto color = [&](uint32_t at) {
        for (int i = 0; i < 3; ++i) {
            const float v = At<float>(state, at + 4 * i);
            if (!std::isfinite(v) || v < 0.0f || v > 1000.0f)
                return false;
        }
        return true;
    };
    const auto angle = [&](uint32_t at) {
        const float v = At<float>(state, at);
        return std::isfinite(v) && std::fabs(v) <= 1000.0f;
    };
    if (!isFlag(kLightOn))
        why = "the outdoor light's switch isn't 0 or 1";
    else if (!isFlag(kFogBytes) || !isFlag(kFogBytes + 1) || !isFlag(kFogBytes + 2) || !isFlag(kFogBytes + 3))
        why = "the fog's switches aren't 0 or 1";
    else if (!angle(kSunUp) || !angle(kSunAround))
        why = "the sun's angles aren't angles";
    else if (!color(kSunColor) || !color(kSkyColor) || !color(kGroundColor))
        why = "the light's colours aren't colours";
    else if (ToneMethod(state) < 0 || ToneMethod(state) > 3)
        why = "the tone map's method isn't 0 to 3";
    else if (At<uint32_t>(state, kParamCount) > kMostParams)
        why = "more than 16 shader parameters";
    if (why)
        return false;
    const uint32_t count = At<uint32_t>(state, kParamCount);
    int entry = -1;
    for (uint32_t i = 0; i < count; ++i) {
        char name[32] = {};
        if (!read(At<const char*>(state, kParams + kParamStride * i + kParamName), name, sizeof(name))) {
            why = "a shader parameter's name can't be read";
            return false;
        }
        if (entry < 0 && SameName(name, kFlirName))
            entry = static_cast<int>(i);
    }
    if (entry < 0 && count == kMostParams) {
        why = "16 shader parameters and none of them FLIRData";
        return false;
    }
    // From here on everything is written.
    const auto grey = [&](uint32_t at, float v) {
        for (int i = 0; i < 3; ++i)
            Put(state, at + 4 * i, v);
    };
    grey(kSunColor, 0.1f);
    grey(kSkyColor, 0.04f);
    grey(kGroundColor, 0.03f);
    Put(state, kSunUp, 60.0f);
    Put(state, kSunAround, 0.0f);
    Put(state, kSkyAngle, 0.0f);
    Put(state, kSunShine, 0.0f);
    Put(state, kShadowHeight, 0.05f);
    state[kLightOn] = 1;
    if (gameFog) {
        const float curve[4] = {3.10895f, -4.22019f, 2.09707f, -0.00166413f}, colorCurve[4] = {4.85817f, -6.21344f, 3.2028f, -0.0264113f};
        std::memcpy(state + kFogCurve, curve, sizeof(curve));
        std::memcpy(state + kFogColorCurve, colorCurve, sizeof(colorCurve));
        Put(state, kFogColor, 0.0f);
        Put(state, kFogColor + 4, 1.0f);
        Put(state, kFogColor + 8, 0.0f);
        Put(state, kFogColorStart, 5.0f);
        Put(state, kFogEnd, 800.0f);
        Put(state, kFogStart, 0.0f);
        Put(state, kFogColorEnd, 1000.0f);
        state[kFogBytes] = 1;
        state[kFogBytes + 1] = 1;
        state[kFogBytes + 2] = 0;
        state[kFogBytes + 3] = 1;
    } else {
        state[kFogBytes + 1] = 0;
    }
    w.added = entry < 0;
    w.entry = entry < 0 ? static_cast<int>(count) : entry;
    w.count = count + (entry < 0 ? 1u : 0u);
    const uint32_t at = kParams + kParamStride * static_cast<uint32_t>(w.entry);
    for (int i = 0; i < 4; ++i)
        Put(state, at + 4 * i, 1.0f);
    if (w.added) {
        std::memset(state + at + 16, 0, kParamStride - 16);
        Put(state, at + kParamName, static_cast<const char*>(kFlirName));  // (this module's own: there for the game's life)
        Put(state, kParamCount, w.count);
    }
    return true;
}

// ---- The eyes kept out of it (weapon.txt "thermaleyes") ----
// The game's own zoom of the night sight switches a whole environment on ("10xENVG": the light, the fog, the colours, FLIRData), which its blend (01797FD0,
// once a frame) lays over the level's for every view. The blend's list of them: pointers from [self+20h] to [self+24h]; in each a skip byte at +9 (read at
// 017980BF, set by none of the level's own), its weight at +0, its parameters' pointers from +70h, how many at +B4h; in a parameter its four numbers at
// +0 and its name's pointer at +10h. The ones with the heat key in them passed over for the one call, and put back as they were.
inline constexpr uint32_t kListFrom = 0x20, kListTo = 0x24, kEntrySkip = 9, kEntryParams = 0x70, kEntryCount = 0xB4, kMostEntries = 64;
using ReadBytes = bool (*)(const void* from, void* out, size_t size);

// Whether the list is gone through now: from a look through the glass on (at: the last), and from the first one found for as long as there is one (found: the
// last). Not the glass alone: the zoom takes the gun and its glass away as it begins, and may be held as long as anyone likes. 1.5 s for its environment to
// come after that; 2 s after the last, for a long frame between two.
inline constexpr uint32_t kZoomComesMs = 1500, kZoomGoesMs = 2000;
inline bool KeepOut(uint32_t now, uint32_t at, uint32_t found) { return Within(now, at, kZoomComesMs) || Within(now, found, kZoomGoesMs); }

struct Held {
    uint8_t* entry[8] = {};
    int count = 0;
};
inline void Hold(const uint8_t* self, ReadBytes read, ReadName name, Held& h) {
    h.count = 0;
    uint8_t* const* ends[2] = {};
    if (!read(self + kListFrom, ends, sizeof(ends)) || ends[1] < ends[0] || static_cast<size_t>(ends[1] - ends[0]) > kMostEntries)
        return;
    const size_t entries = static_cast<size_t>(ends[1] - ends[0]);
    for (size_t i = 0; i < entries && h.count < 8; ++i) {
        uint8_t* entry = nullptr;
        uint8_t skip = 0xFF;
        uint32_t count = 0;
        const uint8_t* params[kMostParams] = {};
        if (!read(ends[0] + i, &entry, sizeof(entry)) || !read(entry + kEntrySkip, &skip, 1) || skip != 0 || !read(entry + kEntryCount, &count, 4) || count == 0 || count > kMostParams ||
            !read(entry + kEntryParams, params, count * sizeof(params[0])))
            continue;
        for (uint32_t p = 0; p < count; ++p) {
            float value[4] = {};
            const char* at = nullptr;
            char word[32] = {};
            if (read(params[p], value, sizeof(value)) && value[3] > 0.0f && read(params[p] + kParamName, &at, sizeof(at)) && name(at, word, sizeof(word)) && SameName(word, kFlirName)) {
                h.entry[h.count++] = entry;
                break;
            }
        }
    }
    for (int i = 0; i < h.count; ++i)
        h.entry[i][kEntrySkip] = 1;
}
inline void Release(const Held& h) {
    for (int i = 0; i < h.count; ++i)
        h.entry[i][kEntrySkip] = 0;
}

}  // namespace thermallook
