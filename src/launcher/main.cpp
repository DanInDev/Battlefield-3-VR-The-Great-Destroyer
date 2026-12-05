// The BF3 VR launcher (docs/LAUNCHER.md, issue #69): one window for the campaign and for VR together. Its look and its window's frame are BF4-VR's
// launcher's (DanInDev/bf4-vr src/launcher/main.cpp: the dialog's paint, fit, show_page, backdrop_of, ink_of, apply_fonts and dialog_proc's
// theme messages, ported; theme.cpp as is). The pages are BF3's own:
//   Campaign  the mod's state, SteamVR and the game; Start runs "Start BF3 VR.bat" beside the launcher (tools/launch_vr.ps1 stays the engine)
//   Together  the VR directory's servers and the player's invites (serverlist.h, invites.h); Join runs join.ps1 beside the launcher with the link
//   Settings  the VR directory's address (bf3vr.ini [together] directory=), bf3vr.ini, the folder, a session report
// What it never does (SAFETY.md): list or join a server that isn't in the VR directory or invited, show or log a password, touch the game's guards.
// The scripts stay the engine behind each button until the launcher does each step itself (docs/LAUNCHER.md "Phases").
//
// Usage: bf3vr_launcher.exe [--page campaign|together|settings] [--shot <file.bmp>]
//   --shot draws the window off-screen (never activated, never in front of anything), saves it as a bitmap and closes: the bench's look at it.

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <windowsx.h>
#include <winhttp.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "launcher/invites.h"
#include "launcher/resource.hpp"
#include "launcher/serverlist.h"
#include "launcher/theme.hpp"

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "version.lib")

namespace bf3vr::launcher {
namespace {

namespace theme = bfvr::launcher::theme;

constexpr UINT_PTR kRefreshTimer = 1;
constexpr UINT kFitMessage = WM_APP + 1;
constexpr UINT kListMessage = WM_APP + 2;  // lparam: a std::string* the directory's answer (or "!why"), owned by the receiver

enum Page { kCampaign, kTogether, kSettings, kPageCount };

// Dialog units, as in launcher.rc.
constexpr RECT kHeaderBand{0, 0, 420, 22};
constexpr RECT kFooterBand{0, 226, 420, 262};
constexpr RECT kArt{10, 32, 260, 218};
constexpr RECT kPanels[kPageCount][2] = {
    {{270, 32, 410, 178}},
    {{10, 32, 290, 218}, {300, 32, 410, 218}},
    {{10, 32, 410, 218}},
};

enum class Tone { kNormal, kGood, kBad };

// A row of the Together list: a server of the directory (and perhaps invited too), or an invite the directory doesn't list now.
struct Row {
    int server = -1;  // index in App::servers
    int invite = -1;  // index in App::invites
};

struct App {
    std::filesystem::path dir;  // the launcher's own folder: the package's
    Page current = kCampaign;
    std::map<int, Tone> tones;
    std::vector<serverlist::Server> servers;
    std::vector<invites::Invite> invites;
    std::vector<Row> rows;
    std::wstring directory;     // its address, from bf3vr.ini
    std::string directorySaid;  // what it last answered (or why not)
    bool directoryOk = true;
    bool fetching = false;
    std::filesystem::path shot;  // --shot
} app;

std::wstring Widen(const std::string& text) {
    if (text.empty())
        return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), size);
    return wide;
}

std::string Narrow(const std::wstring& text) {
    if (text.empty())
        return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string narrow(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), narrow.data(), size, nullptr, nullptr);
    return narrow;
}

std::wstring WindowText(HWND dialog, int control) {
    const HWND item = GetDlgItem(dialog, control);
    std::wstring text(static_cast<size_t>(GetWindowTextLengthW(item)) + 1, L'\0');
    text.resize(static_cast<size_t>(GetWindowTextW(item, text.data(), static_cast<int>(text.size()))));
    const auto first = text.find_first_not_of(L" \t");
    const auto last = text.find_last_not_of(L" \t");
    return first == std::wstring::npos ? std::wstring() : text.substr(first, last - first + 1);
}

void Show(HWND dialog, int control, const std::wstring& text, Tone tone) {
    app.tones[control] = tone;
    SetDlgItemTextW(dialog, control, text.c_str());
    InvalidateRect(GetDlgItem(dialog, control), nullptr, TRUE);
}
void Say(HWND dialog, const std::wstring& message) { Show(dialog, IDC_MESSAGE, message, Tone::kNormal); }
void Fail(HWND dialog, const std::wstring& message) { Show(dialog, IDC_MESSAGE, message, Tone::kBad); }

RECT ToPixels(HWND dialog, RECT area) {
    MapDialogRect(dialog, &area);
    return area;
}

int PageOf(int control) { return control >= 1100 && control < 1400 ? control / 100 - 11 : -1; }

template <typename Visit>
void ForEachChild(HWND dialog, Visit&& visit) {
    for (HWND child = GetWindow(dialog, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT))
        visit(child, GetDlgCtrlID(child));
}

// ---- The files beside the launcher ----

std::filesystem::path Beside(const wchar_t* name) { return app.dir / name; }
bool Exists(const std::filesystem::path& path) {
    std::error_code error;
    return std::filesystem::exists(path, error);
}
std::filesystem::path Ini() { return Beside(L"bf3vr.ini"); }

std::wstring ReadDirectoryAddress() {
    wchar_t value[512]{};
    GetPrivateProfileStringW(L"together", L"directory", L"", value, 512, Ini().c_str());
    return value;
}

bool Running(const wchar_t* exe) {
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return false;
    PROCESSENTRY32W entry{sizeof(entry)};
    bool found = false;
    for (BOOL more = Process32FirstW(snap, &entry); more && !found; more = Process32NextW(snap, &entry))
        found = _wcsicmp(entry.szExeFile, exe) == 0;
    CloseHandle(snap);
    return found;
}

// bf3vr.dll's build as its version resource names it ("commit <hash> of <date>", tools/buildinfo.cmake).
std::wstring DllBuild() {
    const std::wstring dll = Beside(L"bf3vr.dll").wstring();
    DWORD ignored = 0;
    const DWORD size = GetFileVersionInfoSizeW(dll.c_str(), &ignored);
    if (!size)
        return L"";
    std::vector<BYTE> data(size);
    wchar_t* text = nullptr;
    UINT length = 0;
    if (GetFileVersionInfoW(dll.c_str(), 0, size, data.data()) &&
        VerQueryValueW(data.data(), L"\\StringFileInfo\\040904b0\\ProductVersion", reinterpret_cast<void**>(&text), &length) && text) {
        // ("commit <40 hex> of <date>[, with changes not committed]": the hash cut to 7, as tools/report.ps1's RepDllBuild says it)
        std::wstring build = text;
        if (build.rfind(L"commit ", 0) == 0 && build.size() > 14) {
            const size_t end = build.find(L' ', 7);
            build = build.substr(0, 14) + (end == std::wstring::npos ? L"" : build.substr(end));
        }
        return build;
    }
    return L"";
}

// A script beside the launcher in its own console window (they ask questions and say what went wrong there).
bool RunScript(HWND dialog, const std::wstring& script, const std::wstring& arguments) {
    if (!Exists(Beside(script.c_str()))) {
        Fail(dialog, script + L" isn't beside the launcher: unpack the whole package again.");
        return false;
    }
    std::wstring command = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + Beside(script.c_str()).wstring() + L"\" " + arguments;
    STARTUPINFOW start{sizeof(start)};
    PROCESS_INFORMATION process{};
    const BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, app.dir.c_str(), &start, &process);
    SecureZeroMemory(command.data(), command.size() * sizeof(wchar_t));  // (a link's password may be in it)
    if (!ok) {
        Fail(dialog, L"Windows didn't start PowerShell for " + script + L".");
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

void OpenPath(HWND dialog, const std::filesystem::path& path, bool notepad) {
    const std::wstring quoted = L"\"" + path.wstring() + L"\"";
    const auto result = notepad ? ShellExecuteW(dialog, L"open", L"notepad.exe", quoted.c_str(), nullptr, SW_SHOWNORMAL)
                                : ShellExecuteW(dialog, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32)
        Fail(dialog, L"Couldn't open " + path.wstring() + L".");
}

// ---- The VR directory, read off the window's thread ----

// GET <address>/servers: the body, or "!why".
std::string Fetch(const std::wstring& address) {
    std::wstring url = address;
    while (!url.empty() && url.back() == L'/')
        url.pop_back();
    url += L"/servers";
    URL_COMPONENTS parts{sizeof(parts)};
    wchar_t host[256]{}, path[512]{};
    parts.lpszHostName = host, parts.dwHostNameLength = 256, parts.lpszUrlPath = path, parts.dwUrlPathLength = 512;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts))
        return "!the address isn't a web address (http://<host>:47300)";
    std::string body, why;
    const HINTERNET session = WinHttpOpen(L"bf3vr-launcher", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    const HINTERNET connection = session ? WinHttpConnect(session, host, parts.nPort, 0) : nullptr;
    const HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                              parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)
                                         : nullptr;
    if (request)
        WinHttpSetTimeouts(request, 3000, 3000, 4000, 4000);
    if (request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(request, nullptr)) {
        DWORD status = 0, size = sizeof(status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
        for (DWORD available = 0; WinHttpQueryDataAvailable(request, &available) && available > 0 && body.size() < (1u << 20);) {
            std::string chunk(available, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read) || read == 0)
                break;
            body.append(chunk.data(), read);
        }
        if (status != 200)
            why = "!it answered " + std::to_string(status);
    } else {
        why = "!no answer (" + std::to_string(GetLastError()) + ")";
    }
    if (request)
        WinHttpCloseHandle(request);
    if (connection)
        WinHttpCloseHandle(connection);
    if (session)
        WinHttpCloseHandle(session);
    return why.empty() ? body : why;
}

void StartFetch(HWND dialog) {
    if (app.fetching || app.directory.empty())
        return;
    app.fetching = true;
    std::thread([dialog, address = app.directory] {
        auto* answer = new std::string(Fetch(address));
        if (!PostMessageW(dialog, kListMessage, 0, reinterpret_cast<LPARAM>(answer)))
            delete answer;
    }).detach();
}

// ---- The Together page ----

std::wstring RowText(const Row& r) {
    if (r.server >= 0) {
        std::string line = serverlist::Line(app.servers[static_cast<size_t>(r.server)]);
        if (r.invite >= 0)
            line += ", your invite kept";
        return Widen(line);
    }
    const invites::Invite& v = app.invites[static_cast<size_t>(r.invite)];
    return Widen(v.name + " - invited (not in the directory now)");
}

void FillList(HWND dialog) {
    const HWND list = GetDlgItem(dialog, IDC_T_LIST);
    const int selected = ListBox_GetCurSel(list);
    app.rows.clear();
    std::vector<bool> listed(app.invites.size(), false);
    for (size_t s = 0; s < app.servers.size(); ++s) {
        Row r;
        r.server = static_cast<int>(s);
        for (size_t v = 0; v < app.invites.size(); ++v)
            if (app.invites[v].link.guid == app.servers[s].guid)
                r.invite = static_cast<int>(v), listed[v] = true;
        app.rows.push_back(r);
    }
    for (size_t v = 0; v < app.invites.size(); ++v)
        if (!listed[v])
            app.rows.push_back(Row{-1, static_cast<int>(v)});
    ListBox_ResetContent(list);
    for (const Row& r : app.rows)
        ListBox_AddString(list, RowText(r).c_str());
    if (selected >= 0 && selected < static_cast<int>(app.rows.size()))
        ListBox_SetCurSel(list, selected);
    std::wstring dir = app.directory.empty() ? L"none set (Settings)" : app.directory;
    if (!app.directory.empty())
        dir += app.fetching ? L"\r\nasking..." : L"\r\n" + Widen(app.directorySaid);
    Show(dialog, IDC_T_DIR, dir, app.directoryOk ? Tone::kNormal : Tone::kBad);
}

void ShowSelected(HWND dialog) {
    const int i = ListBox_GetCurSel(GetDlgItem(dialog, IDC_T_LIST));
    if (i < 0 || i >= static_cast<int>(app.rows.size())) {
        Show(dialog, IDC_T_SEL, L"Pick a server in the list.", Tone::kNormal);
        return;
    }
    const Row& r = app.rows[static_cast<size_t>(i)];
    std::string text;
    if (r.server >= 0) {
        const serverlist::Server& s = app.servers[static_cast<size_t>(r.server)];
        text = s.name + "\r\nbfvr-sync " + (s.version.empty() ? "?" : s.version) + ", heard " + std::to_string(s.age) + " s ago\r\n";
        text += s.join == "open" ? "open: anyone may join" : r.invite >= 0 ? "invite-only: your invite is kept" : "invite-only: add its host's link below";
    } else {
        const invites::Invite& v = app.invites[static_cast<size_t>(r.invite)];
        text = v.name + "\r\n" + serverlist::Shown(v.link) + "\r\nnot in the directory now: it may be down";
    }
    Show(dialog, IDC_T_SEL, Widen(text), Tone::kNormal);
}

void LoadInvites(HWND dialog) {
    std::string why;
    if (!invites::Load(invites::DefaultPath(), app.invites, &why))
        Fail(dialog, Widen("Invites not read: " + why + "."));
}

void AddInvite(HWND dialog) {
    const HWND edit = GetDlgItem(dialog, IDC_T_LINK);
    std::wstring typed = WindowText(dialog, IDC_T_LINK);
    std::string text = Narrow(typed);
    SecureZeroMemory(typed.data(), typed.size() * sizeof(wchar_t));
    invites::Invite v;
    const bool ok = serverlist::ReadLink(text, v.link);
    SecureZeroMemory(text.data(), text.size());
    SetWindowTextW(edit, L"");
    if (!ok) {
        Fail(dialog, L"That isn't an invite link: it starts vu://join/ and has the server's 32-digit ID (its host makes it with vu-server.ps1 invite).");
        return;
    }
    v.name = "Invited server " + v.link.guid.substr(0, 8);
    for (const serverlist::Server& s : app.servers)
        if (s.guid == v.link.guid && !s.name.empty())
            v.name = s.name;
    invites::Put(app.invites, v);
    std::string why;
    if (!invites::Save(invites::DefaultPath(), app.invites, &why)) {
        Fail(dialog, Widen("The invite wasn't kept: " + why + "."));
        return;
    }
    FillList(dialog);
    Show(dialog, IDC_MESSAGE, Widen("Kept: " + v.name + " (" + serverlist::Shown(v.link) + ")."), Tone::kGood);
}

void ForgetInvite(HWND dialog) {
    const int i = ListBox_GetCurSel(GetDlgItem(dialog, IDC_T_LIST));
    if (i < 0 || i >= static_cast<int>(app.rows.size()) || app.rows[static_cast<size_t>(i)].invite < 0) {
        Say(dialog, L"Pick an invited server to forget (a server the directory lists without your invite has nothing kept).");
        return;
    }
    const size_t v = static_cast<size_t>(app.rows[static_cast<size_t>(i)].invite);
    const std::string name = app.invites[v].name;
    if (MessageBoxW(dialog, Widen("Forget the invite for " + name + "? Its host would have to send the link again.").c_str(), L"BF3 VR launcher",
                    MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    app.invites.erase(app.invites.begin() + static_cast<std::ptrdiff_t>(v));
    std::string why;
    if (!invites::Save(invites::DefaultPath(), app.invites, &why))
        Fail(dialog, Widen("Not saved: " + why + "."));
    else
        Say(dialog, Widen("Forgot " + name + "."));
    FillList(dialog);
    ShowSelected(dialog);
}

void Join(HWND dialog) {
    const int i = ListBox_GetCurSel(GetDlgItem(dialog, IDC_T_LIST));
    if (i < 0 || i >= static_cast<int>(app.rows.size())) {
        Say(dialog, L"Pick a server in the list first.");
        return;
    }
    const Row& r = app.rows[static_cast<size_t>(i)];
    serverlist::Link link;
    if (r.invite >= 0) {
        link = app.invites[static_cast<size_t>(r.invite)].link;
    } else if (app.servers[static_cast<size_t>(r.server)].join == "open") {
        link.guid = app.servers[static_cast<size_t>(r.server)].guid;
    } else {
        Fail(dialog, L"That server is invite-only: ask its host for the invite link and add it below.");
        return;
    }
    if (Running(L"bf3.exe")) {
        Fail(dialog, L"Battlefield 3 is running: close it first (VU starts its own).");
        return;
    }
    // (join.ps1 takes the link as the VU client does, on its command line: the password goes no further than the client itself.)
    std::string full = serverlist::Full(link);
    std::wstring argument = L"-Link \"" + Widen(full) + L"\"";
    SecureZeroMemory(full.data(), full.size());
    const bool started = RunScript(dialog, L"join.ps1", argument);
    SecureZeroMemory(argument.data(), argument.size() * sizeof(wchar_t));
    if (started)
        Show(dialog, IDC_MESSAGE, L"Joining: the join window sets up the mod, SteamVR and the VU client (" + Widen(serverlist::Shown(link)) + L").", Tone::kGood);
}

// ---- The Campaign page and the status ----

void Refresh(HWND dialog) {
    const bool dll = Exists(Beside(L"bf3vr.dll")) && Exists(Beside(L"injector.exe"));
    const std::wstring build = DllBuild();
    Show(dialog, IDC_C_MOD, dll ? (build.empty() ? L"bf3vr.dll beside the launcher" : build) : L"bf3vr.dll or injector.exe missing: unpack the package again",
         dll ? Tone::kNormal : Tone::kBad);
    const bool steamvr = Running(L"vrserver.exe");
    Show(dialog, IDC_C_RUNTIME, steamvr ? L"SteamVR is running" : L"SteamVR isn't running: the start scripts start it", steamvr ? Tone::kGood : Tone::kNormal);
    const bool bf3 = Running(L"bf3.exe"), vu = Running(L"vu.exe");
    Show(dialog, IDC_C_GAME, bf3 ? L"Battlefield 3 is running" : vu ? L"Venice Unleashed is running" : L"not running", bf3 || vu ? Tone::kGood : Tone::kNormal);
    EnableWindow(GetDlgItem(dialog, IDC_C_START), Exists(Beside(L"Start BF3 VR.bat")));
    EnableWindow(GetDlgItem(dialog, IDC_T_JOIN), Exists(Beside(L"join.ps1")));
}

void StartCampaign(HWND dialog) {
    if (Running(L"vu.exe")) {
        Fail(dialog, L"Venice Unleashed is running: close it before the campaign.");
        return;
    }
    const std::wstring bat = Beside(L"Start BF3 VR.bat").wstring();
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(dialog, L"open", bat.c_str(), nullptr, app.dir.c_str(), SW_SHOWNORMAL)) <= 32) {
        Fail(dialog, L"\"Start BF3 VR.bat\" isn't beside the launcher (the campaign's package has it).");
        return;
    }
    Show(dialog, IDC_MESSAGE, L"Starting the campaign: its window says each step (Battlelog's PLAY CAMPAIGN comes next).", Tone::kGood);
}

void SaveDirectory(HWND dialog) {
    const std::wstring value = WindowText(dialog, IDC_S_DIR);
    if (!value.empty() && value.rfind(L"http://", 0) != 0 && value.rfind(L"https://", 0) != 0) {
        Fail(dialog, L"The directory's address starts http:// (such as http://<host>:47300).");
        return;
    }
    if (!Exists(Ini()) || !WritePrivateProfileStringW(L"together", L"directory", value.c_str(), Ini().c_str())) {
        Fail(dialog, L"bf3vr.ini beside the launcher couldn't be written.");
        return;
    }
    app.directory = value;
    app.servers.clear();
    app.directorySaid.clear();
    Say(dialog, value.empty() ? L"No VR directory: the Together page lists your invites only." : L"Saved. The Together page asks it now.");
    StartFetch(dialog);
    FillList(dialog);
}

// ---- The window (BF4-VR's launcher's, ported) ----

void ShowPage(HWND dialog, Page shown) {
    app.current = shown;
    ForEachChild(dialog, [&](HWND child, int control) {
        const int owner = PageOf(control);
        if (owner >= 0)
            ShowWindow(child, owner == shown ? SW_SHOWNA : SW_HIDE);
    });
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_CAMPAIGN), shown == kCampaign);
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_TOGETHER), shown == kTogether);
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_SETTINGS), shown == kSettings);
    SendMessageW(dialog, DM_SETDEFID, shown == kCampaign ? IDC_C_START : shown == kTogether ? IDC_T_JOIN : IDC_S_SAVE, 0);
    InvalidateRect(dialog, nullptr, TRUE);
}

theme::surface BackdropOf(HWND dialog, HWND control) {
    const int id = GetDlgCtrlID(control);
    if (id == IDC_MESSAGE || PageOf(id) < 0)
        return theme::surface::chrome;
    RECT area{};
    GetWindowRect(control, &area);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&area), 2);
    const POINT middle{(area.left + area.right) / 2, (area.top + area.bottom) / 2};
    for (const RECT& panel : kPanels[app.current]) {
        const RECT pixels = ToPixels(dialog, panel);
        if (panel.right > panel.left && PtInRect(&pixels, middle))
            return theme::surface::panel;
    }
    return theme::surface::background;
}

theme::button StyleOf(int control) {
    switch (control) {
    case IDC_TAB_CAMPAIGN:
    case IDC_TAB_TOGETHER:
    case IDC_TAB_SETTINGS: return theme::button::tab;
    case IDC_MINIMIZE: return theme::button::minimize;
    case IDCANCEL: return theme::button::close;
    case IDC_C_START:
    case IDC_T_JOIN: return theme::button::launch;
    case IDC_T_ADD:
    case IDC_S_SAVE: return theme::button::primary;
    default: return theme::button::normal;
    }
}

int CaptionOf(int control) { return PageOf(control) >= 0 ? control % 100 / 10 : 0; }

COLORREF InkOf(int control) {
    switch (CaptionOf(control)) {
    case 4: return theme::color::text;
    case 5:
    case 7: return theme::color::muted;
    case 8: return theme::color::accent;
    default: break;
    }
    const auto shade = app.tones.find(control);
    switch (shade == app.tones.end() ? Tone::kNormal : shade->second) {
    case Tone::kGood: return theme::color::accent;
    case Tone::kBad: return theme::color::error;
    default: return theme::color::text;
    }
}

void ApplyFonts(HWND dialog) {
    ForEachChild(dialog, [&](HWND child, int control) {
        const int kind = CaptionOf(control);
        const theme::font role = kind == 4 ? theme::font::heading : kind == 5 ? theme::font::label : kind >= 7 ? theme::font::note : theme::font::body;
        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(theme::get(role)), TRUE);
    });
}

void Fit(HWND dialog, bool center) {
    const RECT size = ToPixels(dialog, RECT{0, 0, kFooterBand.right, kFooterBand.bottom});
    RECT place{};
    GetWindowRect(dialog, &place);
    if (!app.shot.empty()) {
        place.left = -(size.right + 400), place.top = 0;  // (off every screen: --shot never shows itself)
    } else if (center) {
        MONITORINFO monitor{sizeof(monitor)};
        GetMonitorInfoW(MonitorFromWindow(dialog, MONITOR_DEFAULTTONEAREST), &monitor);
        place.left = (monitor.rcWork.left + monitor.rcWork.right - size.right) / 2;
        place.top = (monitor.rcWork.top + monitor.rcWork.bottom - size.bottom) / 2;
    }
    SetWindowPos(dialog, nullptr, place.left, place.top, size.right, size.bottom, SWP_NOZORDER | SWP_NOACTIVATE);
}

void Paint(HWND dialog, HDC target) {
    RECT client{};
    GetClientRect(dialog, &client);
    const HDC dc = CreateCompatibleDC(target);
    const HBITMAP bitmap = CreateCompatibleBitmap(target, client.right, client.bottom);
    const HGDIOBJ old = SelectObject(dc, bitmap);
    FillRect(dc, &client, theme::brush(theme::surface::background));
    theme::draw_header(dc, ToPixels(dialog, kHeaderBand));
    RECT footer = ToPixels(dialog, kFooterBand);
    footer.bottom = client.bottom;
    theme::draw_footer(dc, footer);
    if (app.current == kCampaign)
        theme::draw_art(dc, ToPixels(dialog, kArt));
    for (const RECT& panel : kPanels[app.current])
        if (panel.right > panel.left)
            theme::draw_panel(dc, ToPixels(dialog, panel));
    BitBlt(target, 0, 0, client.right, client.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

INT_PTR Answer(HWND dialog, LRESULT result) {
    SetWindowLongPtrW(dialog, DWLP_MSGRESULT, result);
    return TRUE;
}

// --shot: the window as drawn, into a 24-bit bitmap file.
bool SaveShot(HWND dialog, const std::filesystem::path& path) {
    RECT r{};
    GetWindowRect(dialog, &r);
    const int w = r.right - r.left, h = r.bottom - r.top;
    const HDC screen = GetDC(nullptr);
    const HDC dc = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, h, 1, 24, BI_RGB};
    void* bits = nullptr;
    const HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    const HGDIOBJ old = SelectObject(dc, bitmap);
    // (Not PW_RENDERFULLCONTENT: that reads DWM's picture, and DWM composes nothing off every screen: it came out black. Plain PrintWindow has the
    // window paint itself, children included, through WM_PRINT.)
    const bool drawn = PrintWindow(dialog, dc, 0) != FALSE;
    GdiFlush();
    const DWORD stride = (static_cast<DWORD>(w) * 3 + 3) & ~3u, image = stride * static_cast<DWORD>(h);
    BITMAPFILEHEADER head{0x4D42, static_cast<DWORD>(sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + image), 0, 0,
                          static_cast<DWORD>(sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER))};
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(&head), sizeof(head));
    file.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(BITMAPINFOHEADER));
    file.write(static_cast<const char*>(bits), image);
    const bool ok = drawn && file.good();
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    return ok;
}

void InitWindow(HWND dialog) {
    theme::set_brand(L"BF3", L"BATTLEFIELD 3");
    theme::create(dialog);
    ApplyFonts(dialog);
    ForEachChild(dialog, [](HWND child, int) {
        if ((GetWindowLongW(child, GWL_STYLE) & BS_TYPEMASK) == BS_OWNERDRAW) {
            wchar_t name[16]{};
            GetClassNameW(child, name, 16);
            if (_wcsicmp(name, L"Button") == 0)
                theme::attach(child);
        }
    });
    theme::frame(dialog);
    Fit(dialog, true);
}

INT_PTR CALLBACK DialogProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_INITDIALOG:
        InitWindow(dialog);
        app.directory = ReadDirectoryAddress();
        SetDlgItemTextW(dialog, IDC_S_DIR, app.directory.c_str());
        LoadInvites(dialog);
        Refresh(dialog);
        FillList(dialog);
        ShowSelected(dialog);
        ShowPage(dialog, static_cast<Page>(lparam));
        StartFetch(dialog);
        if (app.shot.empty()) {
            Say(dialog, L"BF3 VR. Campaign: the original mod's single player. Together: VR on bfvr-sync servers, ours or invited (docs/SAFETY.md).");
            SetTimer(dialog, kRefreshTimer, 2000, nullptr);
        }
        return TRUE;
    case WM_TIMER:
        Refresh(dialog);
        return TRUE;
    case kListMessage: {
        std::unique_ptr<std::string> answer(reinterpret_cast<std::string*>(lparam));
        app.fetching = false;
        if (!answer->empty() && (*answer)[0] == '!') {
            app.directorySaid = answer->substr(1);
            app.directoryOk = false;
            app.servers.clear();
        } else {
            std::string why;
            int skipped = 0;
            app.directoryOk = serverlist::ReadDirectory(*answer, app.servers, &why, &skipped);
            if (app.directoryOk)
                app.directorySaid = std::to_string(app.servers.size()) + (app.servers.size() == 1 ? " server" : " servers") + " listed";
            else
                app.directorySaid = "not a VR directory's answer (" + why + ")";
        }
        FillList(dialog);
        ShowSelected(dialog);
        return TRUE;
    }
    case WM_NCCALCSIZE:
        return wparam ? Answer(dialog, 0) : FALSE;
    case WM_NCHITTEST: {
        POINT point{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        ScreenToClient(dialog, &point);
        return Answer(dialog, point.y < ToPixels(dialog, kHeaderBand).bottom ? HTCAPTION : HTCLIENT);
    }
    case WM_ERASEBKGND:
        return Answer(dialog, 1);
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        const HDC dc = BeginPaint(dialog, &paint);
        Paint(dialog, dc);
        EndPaint(dialog, &paint);
        return TRUE;
    }
    case WM_PRINTCLIENT:
        Paint(dialog, reinterpret_cast<HDC>(wparam));
        return TRUE;
    case WM_DRAWITEM: {
        const auto& item = *reinterpret_cast<const DRAWITEMSTRUCT*>(lparam);
        theme::draw_button(item, StyleOf(static_cast<int>(item.CtlID)), BackdropOf(dialog, item.hwndItem));
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        const auto control = reinterpret_cast<HWND>(lparam);
        const theme::surface area = BackdropOf(dialog, control);
        const auto dc = reinterpret_cast<HDC>(wparam);
        SetTextColor(dc, InkOf(GetDlgCtrlID(control)));
        SetBkColor(dc, theme::fill(area));
        return reinterpret_cast<INT_PTR>(theme::brush(area));
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        const auto dc = reinterpret_cast<HDC>(wparam);
        SetTextColor(dc, theme::color::text);
        SetBkColor(dc, theme::color::raised);
        SetDCBrushColor(dc, theme::color::raised);
        return reinterpret_cast<INT_PTR>(GetStockObject(DC_BRUSH));
    }
    case WM_DPICHANGED:
        theme::create(dialog);
        ApplyFonts(dialog);
        PostMessageW(dialog, kFitMessage, 0, 0);
        return FALSE;
    case kFitMessage:
        Fit(dialog, false);
        InvalidateRect(dialog, nullptr, TRUE);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDC_TAB_CAMPAIGN: ShowPage(dialog, kCampaign); break;
        case IDC_TAB_TOGETHER: ShowPage(dialog, kTogether); StartFetch(dialog); break;
        case IDC_TAB_SETTINGS: ShowPage(dialog, kSettings); break;
        case IDC_MINIMIZE: ShowWindow(dialog, SW_MINIMIZE); break;
        case IDC_C_START: StartCampaign(dialog); break;
        case IDC_C_LOG:
            if (Exists(Beside(L"bf3vr.log")))
                OpenPath(dialog, Beside(L"bf3vr.log"), true);
            else
                Say(dialog, L"No bf3vr.log yet: the mod writes it when the game starts with it.");
            break;
        case IDC_T_LIST:
            if (HIWORD(wparam) == LBN_SELCHANGE)
                ShowSelected(dialog);
            else if (HIWORD(wparam) == LBN_DBLCLK)
                Join(dialog);
            break;
        case IDC_T_ADD: AddInvite(dialog); break;
        case IDC_T_JOIN: Join(dialog); break;
        case IDC_T_REFRESH: StartFetch(dialog); FillList(dialog); break;
        case IDC_T_REMOVE: ForgetInvite(dialog); break;
        case IDC_S_SAVE: SaveDirectory(dialog); break;
        case IDC_S_INI: OpenPath(dialog, Ini(), true); break;
        case IDC_S_FOLDER: OpenPath(dialog, app.dir, false); break;
        case IDC_S_REPORT:
            if (RunScript(dialog, L"session-report.ps1", L""))
                Say(dialog, L"The report's window says where the zip is: send it to the host yourself.");
            break;
        case IDCANCEL:
            KillTimer(dialog, kRefreshTimer);
            EndDialog(dialog, 0);
            break;
        default: return FALSE;
        }
        return TRUE;
    }
    return FALSE;
}

}  // namespace
}  // namespace bf3vr::launcher

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    using namespace bf3vr::launcher;
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);  // (bf3vr.dll sits beside: this process never loads it)
    wchar_t path[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    app.dir = length && length < MAX_PATH ? std::filesystem::path(path).parent_path() : std::filesystem::current_path();

    Page page = kCampaign;
    int count = 0;
    wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    for (int i = 1; arguments && i + 1 < count; ++i) {
        if (_wcsicmp(arguments[i], L"--page") == 0) {
            const wchar_t* p = arguments[++i];
            page = _wcsicmp(p, L"together") == 0 ? kTogether : _wcsicmp(p, L"settings") == 0 ? kSettings : kCampaign;
        } else if (_wcsicmp(arguments[i], L"--shot") == 0) {
            app.shot = arguments[++i];
        }
    }
    LocalFree(arguments);

    const INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    int result = 0;
    if (app.shot.empty()) {
        result = static_cast<int>(DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_MAIN), nullptr, DialogProc, page));
    } else {
        // Drawn off-screen and never activated: no focus is taken from whatever the owner is doing.
        const HWND dialog = CreateDialogParamW(instance, MAKEINTRESOURCEW(IDD_MAIN), nullptr, DialogProc, page);
        if (dialog) {
            ShowWindow(dialog, SW_SHOWNOACTIVATE);
            for (int k = 0; k < 200 && (k < 20 || app.fetching); ++k) {  // (half a second, longer while the directory is asked: 5 s at most)
                MSG msg;
                while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
                Sleep(25);
            }
            result = SaveShot(dialog, app.shot) ? 0 : 2;
            DestroyWindow(dialog);
        } else {
            result = 3;
        }
    }
    theme::destroy();
    if (SUCCEEDED(com))
        CoUninitialize();
    return result;
}
