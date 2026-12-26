#pragma once
// Whether the binding SteamVR uses for this game has the vibration, read from SteamVR's own files (never written): SteamVR's OpenXR names no source for an
// output, so the runtime itself can't be asked (buzzplan.h, the hint). What the files look like, seen on one PC with SteamVR 2.19 (two bindings chosen for
// other programs; nobody has had one for this game there): docs/research/vibration.md section 5.
//   %LOCALAPPDATA%\openvr\openvrpaths.vrpath   where SteamVR and its settings are ("runtime", "config")
//   <config>\steamvr.vrsettings                 a section for each program ("steam.app.1238820"), in it the binding a player has chosen for a controller's
//                                               type: "knuckles_250820_CurrentURL_...": "vr-input-workshop://2961695607". No such line: the default.
//   ...\workshop\content\250820\2961695607\     that binding, a JSON text: "bindings": {"/actions/gameplay": {"haptics": [{"output": ..., "path": ...}]}}
// Nobody documents these. So what isn't there as expected counts as not read, never as a binding without the vibration.
// Header only, no files, no game: tools/buzzplantest.cpp checks it. src/buzzrun.cpp reads the files.

#include <cstring>
#include <string>
#include <vector>

#include "buzzplan.h"

namespace buzzsaved {

// ---- as much JSON as this needs: a value's text, its members ----
struct Span {
    const char* at = nullptr;
    const char* end = nullptr;
    bool Is(char first) const { return at && at < end && *at == first; }
};
inline const char* Skip(const char* p, const char* end) {
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ',' || *p == ':'))
        ++p;
    return p;
}
// The end of the value that begins at p (null: cut short).
inline const char* After(const char* p, const char* end) {
    if (p >= end)
        return nullptr;
    if (*p == '"') {
        for (++p; p < end; ++p) {
            if (*p == '\\')
                ++p;
            else if (*p == '"')
                return p + 1;
        }
        return nullptr;
    }
    if (*p == '{' || *p == '[') {
        for (int depth = 0; p < end;) {
            if (*p == '"') {
                p = After(p, end);
                if (!p)
                    return nullptr;
                continue;
            }
            depth += *p == '{' || *p == '[' ? 1 : *p == '}' || *p == ']' ? -1 : 0;
            ++p;
            if (depth == 0)
                return p;
        }
        return nullptr;
    }
    const char* const from = p;
    while (p < end && !std::strchr(",:]} \t\r\n", *p))
        ++p;
    return p > from ? p : nullptr;
}
inline Span Whole(const std::string& text) {
    const char *p = text.data(), *end = p + text.size();
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0)
        p += 3;
    p = Skip(p, end);
    const char* to = After(p, end);
    return to ? Span{p, to} : Span{};
}
inline std::string Text(Span v) {  // (a string's, its escapes undone; a \u one is left a '?')
    std::string out;
    if (!v.Is('"'))
        return out;
    for (const char* p = v.at + 1; p < v.end - 1; ++p) {
        if (*p != '\\') {
            out += *p;
            continue;
        }
        if (++p >= v.end - 1)
            break;
        if (*p == 'u')
            out += '?', p += 4;
        else
            out += *p == 'n' ? '\n' : *p == 't' ? '\t' : *p == 'r' ? '\r' : *p;
    }
    return out;
}
// Every member of an object (its key and its value), every entry of a list (an empty key).
template <typename F>
void Each(Span v, F&& f) {
    const bool object = v.Is('{');
    if (!object && !v.Is('['))
        return;
    for (const char* p = Skip(v.at + 1, v.end - 1); p < v.end - 1; p = Skip(p, v.end - 1)) {
        std::string key;
        if (object) {
            const char* to = After(p, v.end - 1);
            if (!to || *p != '"')
                return;
            key = Text({p, to});
            p = Skip(to, v.end - 1);
        }
        const char* to = After(p, v.end - 1);
        if (!to)
            return;
        f(key, Span{p, to});
        p = to;
    }
}
inline Span Member(Span v, const char* key) {
    Span found;
    Each(v, [&](const std::string& k, Span value) {
        if (!found.at && k == key)
            found = value;
    });
    return v.Is('{') ? found : Span{};
}

// ---- openvrpaths.vrpath ----
inline std::vector<std::string> Folders(const std::string& paths, const char* which) {
    std::vector<std::string> out;
    Each(Member(Whole(paths), which), [&](const std::string&, Span v) {
        if (v.Is('"'))
            out.push_back(Text(v));
    });
    return out;
}

// ---- steamvr.vrsettings ----
inline bool ThisGame(const std::string& section) {  // as Steam started it, or as SteamVR names a program by its own (... .bf3.exe)
    constexpr const char* kExe = ".bf3.exe";
    const size_t n = std::strlen(kExe);
    return section == "steam.app.1238820" || (section.size() > n && buzzplan::Has(section.c_str() + section.size() - n, kExe));
}
// SteamVR's own name of a controller's type (its driver's), for the profiles that stand for one alone. The Touch's stands for many (Quest, Pico, ...).
inline const char* TypeOf(buzzplan::Pad pad) {
    switch (pad) {
    case buzzplan::kIndex: return "knuckles";
    case buzzplan::kFrame: return "frame_controller";
    case buzzplan::kWand: return "vive_controller";
    case buzzplan::kMotion: return "holographic_controller";
    case buzzplan::kReverb: return "hpmotioncontroller";
    case buzzplan::kCosmos: return "vive_cosmos_controller";
    case buzzplan::kFocus3: return "vive_focus3_controller";
    default: return nullptr;
    }
}
inline bool Fits(const std::string& key, buzzplan::Pad pad) {
    const auto begins = [&](const char* type) { return key.compare(0, std::strlen(type), type) == 0 && key[std::strlen(type)] == '_'; };
    if (const char* own = TypeOf(pad))
        return begins(own);
    for (int p = buzzplan::kOtherPad; p <= buzzplan::kSimple; ++p)
        if (const char* other = TypeOf(static_cast<buzzplan::Pad>(p)))
            if (begins(other))
                return false;
    // (Whatever else goes by the Touch's: "oculus_touch", "pico_controller"... Never a gamepad's binding, a tracker's or a headset's own buttons'.)
    return buzzplan::Has(key.c_str(), "touch") || buzzplan::Has(key.c_str(), "controller");
}
// The binding a player has chosen for this game and that controller: its address, "" with none (the default). read: the settings' text is what it should be.
inline std::string Chosen(const std::string& settings, buzzplan::Pad pad, bool& read) {
    const Span all = Whole(settings);
    read = all.Is('{');
    std::string url;
    Each(all, [&](const std::string& section, Span values) {
        if (!values.Is('{') || !ThisGame(section))
            return;
        Each(values, [&](const std::string& key, Span value) {
            if (url.empty() && value.Is('"') && key.find("_CurrentURL") != std::string::npos && Fits(key, pad))
                url = Text(value);
        });
    });
    return url;
}
// That address: a workshop's number (a folder of its own under SteamVR's workshop), or a file's path; neither: both empty.
struct Place {
    std::string workshop, file;
};
inline Place PlaceOf(const std::string& url) {
    Place p;
    constexpr const char *kWorkshop = "vr-input-workshop://", *kFile = "file:///";
    if (url.compare(0, std::strlen(kWorkshop), kWorkshop) == 0) {
        p.workshop = url.substr(std::strlen(kWorkshop));
        if (p.workshop.empty() || p.workshop.find_first_not_of("0123456789") != std::string::npos)
            p.workshop.clear();
    } else if (url.compare(0, std::strlen(kFile), kFile) == 0) {
        const std::string rest = url.substr(std::strlen(kFile));
        const auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
        for (size_t i = 0; i < rest.size(); ++i) {
            if (rest[i] == '%' && i + 2 < rest.size() && hex(rest[i + 1]) >= 0 && hex(rest[i + 2]) >= 0)
                p.file += static_cast<char>(hex(rest[i + 1]) * 16 + hex(rest[i + 2])), i += 2;
            else
                p.file += rest[i] == '/' ? '\\' : rest[i];
        }
    }
    return p;
}

// ---- a binding's file ----
// The hands whose vibration it has (bit 0 the left, bit 1 the right); -1: not a binding as expected, or one with nothing for the mod's own action set
// (input.cpp's "gameplay": made for another program, or its name isn't what's thought here).
inline int Hands(const std::string& binding) {
    const Span sets = Member(Whole(binding), "bindings");
    if (!sets.Is('{'))
        return -1;
    int hands = 0, inputs = 0;
    Each(sets, [&](const std::string& name, Span set) {
        if (name != "/actions/gameplay")
            return;
        Each(Member(set, "sources"), [&](const std::string&, Span) { ++inputs; });
        Each(Member(set, "haptics"), [&](const std::string&, Span one) {
            const std::string to = Text(Member(one, "output")), path = Text(Member(one, "path"));
            const bool left = path.find("/hand/left/") != std::string::npos || buzzplan::Has(to.c_str(), "haptic_left");
            const bool right = path.find("/hand/right/") != std::string::npos || buzzplan::Has(to.c_str(), "haptic_right");
            hands |= left ? 1 : 0, hands |= right ? 2 : 0;
            if (!left && !right)
                hands |= 3;  // (some vibration, whose isn't clear: not called missing)
        });
    });
    return inputs || hands ? hands : -1;
}

}  // namespace buzzsaved
