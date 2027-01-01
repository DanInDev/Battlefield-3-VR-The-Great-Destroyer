#pragma once
// The launcher's "Check for updates" (docs/LAUNCHER.md "Updates"; BF4-VR's src/launcher/update.cpp is the model): this fork's releases read from
// GitHub, only when the player presses the button. Engine-free and windowless but for Get and Sha256 (update.cpp); tools/launcherreadytest.cpp runs it.
// The release's installer is taken only from this fork's own release downloads, and only when its bytes have the SHA-256 GitHub lists for it.

#include <cctype>
#include <string>
#include <string_view>

#include "serverlist.h"

namespace update {

inline constexpr const char* kFeed = "https://api.github.com/repos/DanInDev/Battlefield-3-VR-The-Great-Destroyer/releases?per_page=20";
inline constexpr const char* kPage = "https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/releases";
inline constexpr const char* kDownloads = "https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/releases/download/";
inline constexpr const char* kInstaller = "BF3-VR-Setup.exe";

struct Release {
    std::string tag;     // "v0.2.0-multiplayer"
    std::string url;     // the installer's download, "" when the release has none of ours
    std::string sha256;  // 64 lower-case hex digits, "" when GitHub lists none
};

// "v0.2.10-multiplayer" against "0.2.9": by number, a leading v and whatever follows the numbers ignored. Negative, 0 or positive.
inline int Compare(std::string_view a, std::string_view b) {
    const auto take = [](std::string_view& v) {
        long part = 0;
        size_t i = 0;
        for (; i < v.size() && i < 9 && std::isdigit(static_cast<unsigned char>(v[i])); ++i)
            part = part * 10 + (v[i] - '0');
        v = i < v.size() && v[i] == '.' ? v.substr(i + 1) : std::string_view{};
        return part;
    };
    for (std::string_view* v : {&a, &b})
        if (!v->empty() && (v->front() == 'v' || v->front() == 'V'))
            v->remove_prefix(1);
    while (!a.empty() || !b.empty()) {
        const long x = take(a), y = take(b);
        if (x != y)
            return x < y ? -1 : 1;
    }
    return 0;
}

namespace detail {

// Walks an object at s[i] ('{'), each key handed to take(key, i), which reads or skips its value. false if it isn't one or doesn't end.
template <typename Take>
bool Object(std::string_view s, size_t& i, Take&& take) {
    using namespace serverlist::detail;
    SkipSpace(s, i);
    if (i >= s.size() || s[i] != '{')
        return false;
    for (++i;;) {
        SkipSpace(s, i);
        if (i >= s.size())
            return false;
        if (s[i] == '}')
            return ++i, true;
        if (s[i] == ',') {
            ++i;
            continue;
        }
        std::string key;
        if (!String(s, i, key))
            return false;
        SkipSpace(s, i);
        if (i >= s.size() || s[i] != ':')
            return false;
        ++i;
        SkipSpace(s, i);
        if (!take(key, i))
            return false;
    }
}

template <typename Each>
bool Array(std::string_view s, size_t& i, Each&& each) {
    using namespace serverlist::detail;
    SkipSpace(s, i);
    if (i >= s.size() || s[i] != '[')
        return false;
    for (++i;;) {
        SkipSpace(s, i);
        if (i >= s.size())
            return false;
        if (s[i] == ']')
            return ++i, true;
        if (s[i] == ',') {
            ++i;
            continue;
        }
        if (!each(i))
            return false;
    }
}

}  // namespace detail

// The newest multiplayer release in GitHub's list: pre-releases too (all of ours are), drafts and the campaign's tags not. false when the answer
// isn't a list of releases; out.tag is "" when none is there.
inline bool Newest(std::string_view json, Release& out) {
    using serverlist::detail::Skip;
    using serverlist::detail::String;
    out = {};
    size_t i = 0;
    return detail::Array(json, i, [&](size_t& at) {
        Release one;
        bool draft = false;
        const bool read = detail::Object(json, at, [&](const std::string& key, size_t& v) {
            if (key == "tag_name")
                return String(json, v, one.tag);
            if (key == "draft") {
                draft = json.substr(v, 4) == "true";
                return Skip(json, v);
            }
            if (key != "assets")
                return Skip(json, v);
            return detail::Array(json, v, [&](size_t& a) {
                std::string name, url, digest;
                const bool ok = detail::Object(json, a, [&](const std::string& field, size_t& w) {
                    if (w < json.size() && json[w] == '"') {
                        if (field == "name")
                            return String(json, w, name);
                        if (field == "browser_download_url")
                            return String(json, w, url);
                        if (field == "digest")
                            return String(json, w, digest);
                    }
                    return Skip(json, w);
                });
                if (ok && name == kInstaller && url.rfind(kDownloads, 0) == 0) {
                    one.url = url;
                    const std::string hex = digest.rfind("sha256:", 0) == 0 ? serverlist::Lower(std::string_view(digest).substr(7)) : "";
                    if (hex.size() == 64 && hex.find_first_not_of("0123456789abcdef") == std::string::npos)
                        one.sha256 = hex;
                }
                return ok;
            });
        });
        const bool ours = one.tag.size() > 1 && one.tag[0] == 'v' &&
                          (one.tag.find("-multiplayer") != std::string::npos || one.tag.find("-together") != std::string::npos);
        if (read && !draft && ours && (out.tag.empty() || Compare(one.tag, out.tag) > 0))
            out = one;
        return read;
    });
}

// An https address's bytes (redirects followed, https only), at most most of them. false with why.
bool Get(const std::string& url, size_t most, std::string& body, std::string& why);
// Lower-case hex, "" when Windows couldn't.
std::string Sha256(const std::string& bytes);

}  // namespace update
