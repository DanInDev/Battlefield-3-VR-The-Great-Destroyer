#pragma once

// The one place outside the campaign where the mod may run: a Venice Unleashed client that its own command line joins to a server the
// player has named in bf3vr.ini ([together] servers = <guid>[, <guid> ...]), the player's own private server (the bf3-vr project's
// docs/SAFETY.md: unlisted, passworded, our own). Nothing else: not VU's server browser (no link on the line), not a VU server process
// (-server), not a retail multiplayer start (that's campaign.h's refusal), not a server no one named. With no [together] servers the
// answer is always no, so a build with this header behaves as the campaign-only mod did.
//
// How VU starts a client into a server: vu.exe "vu://join/<server guid>/<password>" (bf3-vr tools/vu-server.ps1 join). The password is
// never kept, shown or compared; only the guid is read. Header only, nothing of Windows: tools/togethertest.cpp runs it offline.

#include <cstddef>
#include <string>
#include <vector>

namespace together {

enum class Verdict {
    kOurServer,       // a VU client joined by its own line to a server on the list
    kNoList,          // bf3vr.ini names no server: never
    kServerProcess,   // a VU server (-server), not a client
    kNoJoinLink,      // no vu://join link on the line (VU's browser, a bare start, not VU at all)
    kManyLinks,       // more than one link: can't tell which server
    kNotListed,       // a link to a server not on the list
};

inline const char* Words(Verdict v) {
    switch (v) {
    case Verdict::kOurServer: return "a VU client joining a server named in [together] servers";
    case Verdict::kNoList: return "no server named in bf3vr.ini [together] servers";
    case Verdict::kServerProcess: return "a VU server process, not a client";
    case Verdict::kNoJoinLink: return "no vu://join link on the command line";
    case Verdict::kManyLinks: return "more than one vu://join link on the command line";
    case Verdict::kNotListed: return "the server joined isn't named in [together] servers";
    }
    return "?";
}

namespace detail {

inline wchar_t Lower(wchar_t c) { return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>(c - L'A' + L'a') : c; }

inline std::wstring Lowered(const std::wstring& s) {
    std::wstring out(s);
    for (auto& c : out)
        c = Lower(c);
    return out;
}

inline bool IsGuidChar(wchar_t c) { return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || c == L'-'; }

// A guid as VU prints it: 32 hex digits, with or without its four dashes (8-4-4-4-12), lowered. Empty if it isn't one.
inline std::wstring Guid(const std::wstring& s) {
    const std::wstring low = Lowered(s);
    std::wstring hex;
    for (wchar_t c : low) {
        if (!IsGuidChar(c))
            return {};
        if (c != L'-')
            hex += c;
    }
    if (hex.size() != 32)
        return {};
    if (low.size() == 36 && (low[8] != L'-' || low[13] != L'-' || low[18] != L'-' || low[23] != L'-'))
        return {};
    if (low.size() != 32 && low.size() != 36)
        return {};
    return hex;
}

// The ini's list: guids split by commas, semicolons or spaces; anything that isn't a guid is dropped.
inline std::vector<std::wstring> List(const wchar_t* text) {
    std::vector<std::wstring> out;
    if (!text)
        return out;
    std::wstring word;
    for (const wchar_t* p = text;; ++p) {
        const wchar_t c = *p;
        if (c == 0 || c == L',' || c == L';' || c == L' ' || c == L'\t') {
            const std::wstring g = Guid(word);
            if (!g.empty())
                out.push_back(g);
            word.clear();
            if (c == 0)
                break;
        } else {
            word += c;
        }
    }
    return out;
}

// True when -server stands as a word of its own, quoted or not (the program sees "-server" as -server). -serverInstancePath and the
// like are other options. Errs to "server": a refusal is the safe side.
inline bool HasServerOption(const std::wstring& low) {
    auto edge = [](wchar_t c) { return c == L' ' || c == L'\t' || c == L'"'; };
    for (size_t i = 0; i < low.size(); ++i) {
        if (low.compare(i, 7, L"-server") != 0)
            continue;
        const bool startOk = i == 0 || edge(low[i - 1]);
        const size_t end = i + 7;
        const bool endOk = end == low.size() || edge(low[end]);
        if (startOk && endOk)
            return true;
    }
    return false;
}

}  // namespace detail

struct Judgement {
    Verdict verdict = Verdict::kNoJoinLink;
    std::wstring guid;  // the server joined (lowered, no dashes), when a link was read
};

// line: the process's own command line (GetCommandLineW); servers: the ini's [together] servers.
inline Judgement Judge(const wchar_t* line, const wchar_t* servers) {
    Judgement j;
    const std::vector<std::wstring> allowed = detail::List(servers);
    if (allowed.empty()) {
        j.verdict = Verdict::kNoList;
        return j;
    }
    const std::wstring low = detail::Lowered(line ? line : L"");
    if (detail::HasServerOption(low)) {
        j.verdict = Verdict::kServerProcess;
        return j;
    }
    static const std::wstring kLink = L"vu://join/";
    size_t at = low.find(kLink);
    if (at == std::wstring::npos) {
        j.verdict = Verdict::kNoJoinLink;
        return j;
    }
    if (low.find(kLink, at + kLink.size()) != std::wstring::npos) {
        j.verdict = Verdict::kManyLinks;
        return j;
    }
    size_t from = at + kLink.size(), to = from;
    while (to < low.size() && low[to] != L'/' && low[to] != L'"' && low[to] != L' ' && low[to] != L'\t')
        ++to;
    j.guid = detail::Guid(low.substr(from, to - from));
    if (j.guid.empty()) {
        j.verdict = Verdict::kNoJoinLink;
        return j;
    }
    for (const auto& g : allowed) {
        if (g == j.guid) {
            j.verdict = Verdict::kOurServer;
            return j;
        }
    }
    j.verdict = Verdict::kNotListed;
    return j;
}

}  // namespace together
