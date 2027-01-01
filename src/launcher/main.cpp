// The BF3 VR launcher (docs/LAUNCHER.md, issue #69): one window for the campaign and for VR together. Its look and its window's frame are BF4-VR's
// launcher's (DanInDev/bf4-vr src/launcher/main.cpp: the dialog's paint, fit, show_page, backdrop_of, ink_of, apply_fonts and dialog_proc's
// theme messages, ported; theme.cpp as is). The pages are BF3's own:
//   Campaign  the mod's state, SteamVR and the game; Start runs "Start BF3 VR.bat" beside the launcher (tools/launch_vr.ps1 stays the engine)
//   Together  the VR directory's servers and the player's invites (serverlist.h, invites.h); Join runs join.ps1 beside the launcher with the link
//   Settings  bf3vr.ini's player settings, each with what it does and its range (settingsfile.h), edited in place; the folder, a session report
// What it never does (SAFETY.md): list or join a server that isn't in the VR directory or invited, show or log a password, touch the game's guards.
// The scripts stay the engine behind each button until the launcher does each step itself (docs/LAUNCHER.md "Phases").
//
//   Host      the server on this PC (server/vu-server.ps1's instance) read over RCON (hosting.h); Start runs server\host.ps1, the game's buttons and Stop
//             vu-server.ps1, the invite link to the clipboard
//   Setup     what this PC still needs, each with its button (ready.h), and the updates (update.h); the first page until all is there
// Usage: bf3vr_launcher.exe [--page setup|campaign|together|host|rules|advanced|settings|weapons] [--change <section> <key> <value>]... [--save] [--shot <file.bmp>]
//   --change and --save: the Settings page (or rules, for [host]) given each value as if typed, then Save pressed (the bench's check of the page without a click).
//   --shot draws the window off-screen (never activated, never in front of anything), saves it as a bitmap and closes: the bench's look at it.

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <windowsx.h>
#include <winhttp.h>

#include <uxtheme.h>

#include <algorithm>
#include <array>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "launcher/botlevels.h"
#include "launcher/hostgame.h"
#include "launcher/hosting.h"
#include "launcher/invites.h"
#include "gunstatus.h"
#include "launcher/ready.h"
#include "launcher/resource.hpp"
#include "launcher/serverlist.h"
#include "launcher/settingsfile.h"
#include "launcher/theme.hpp"
#include "launcher/update.h"
#include "launcherversion.h"

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "version.lib")

namespace bf3vr::launcher {
namespace {

namespace theme = bfvr::launcher::theme;

constexpr UINT_PTR kRefreshTimer = 1;
constexpr UINT kFitMessage = WM_APP + 1;
constexpr UINT kListMessage = WM_APP + 2;  // lparam: a std::string* the directory's answer (or "!why"), owned by the receiver
constexpr UINT kHostMessage = WM_APP + 3;  // lparam: a HostLook* (the Host page's look at this PC's server), owned by the receiver
constexpr UINT kUpdateMessage = WM_APP + 6;  // lparam: an UpdateSaid* (the releases' answer, or the installer fetched), owned by the receiver
constexpr UINT kSaidMessage = WM_APP + 4;  // lparam: a std::wstring* what a hidden script said last, owned by the receiver

// (In the order of the controls' hundreds, PageOf: 11xx Campaign, 12xx Together, 13xx Settings, 14xx Host, 15xx Weapons, 16xx the Host page's Advanced, 17xx Setup, 18xx the Host page's Game rules (with the 13xx controls).
// Weapons has no tab for now (the owner, 2027-01-01; launcher.rc): --page weapons still shows it. The tabs' order is launcher.rc's.)
enum Page { kCampaign, kTogether, kSettings, kHost, kWeapons, kAdvanced, kReady, kRules, kPageCount };

// Dialog units, as in launcher.rc.
constexpr RECT kHeaderBand{0, 0, 420, 22};
constexpr RECT kFooterBand{0, 226, 420, 262};
constexpr RECT kArt{10, 32, 260, 218};
constexpr RECT kPanels[kPageCount][3] = {
    {{270, 32, 410, 178}},
    {{10, 30, 410, 160}, {10, 164, 290, 222}, {300, 164, 410, 222}},  // the toolbar and the table; the selected server; Join
    {{10, 32, 250, 218}, {256, 32, 410, 218}},  // the settings; the picked one
    {{10, 32, 290, 218}, {300, 32, 410, 218}},  // the server's state; the session's buttons
    {{10, 32, 270, 218}, {276, 32, 410, 218}},  // every gun; a reload by hand
    {{10, 32, 290, 218}, {300, 32, 410, 218}},  // the server's password, folder and ports; what to know
    {{10, 32, 290, 218}, {300, 32, 410, 218}},  // what this PC needs; where to go from here
    {{10, 32, 250, 218}, {256, 32, 410, 218}},  // the server's rules; the picked one (as Settings)
};

enum class Tone { kNormal, kGood, kBad };

struct App {
    std::filesystem::path dir;  // the launcher's own folder: the package's
    Page current = kCampaign;
    std::map<int, Tone> tones;
    std::vector<serverlist::Server> servers;
    std::vector<invites::Invite> invites;
    std::vector<serverlist::Entry> rows;  // the table as shown: searched, filtered, sorted
    size_t total = 0;                     // its rows before the search and the filter
    std::string search;
    bool vrOnly = false;
    serverlist::Column sortColumn = serverlist::Column::kPlayers;
    bool sortDown = true;
    bool filling = false;     // (the table being refilled: its selection changes are FillList's own)
    ULONGLONG fetchedAt = 0;  // when the directory last answered (GetTickCount64), 0 never
    std::wstring directory;     // its address, from bf3vr.ini
    std::string directorySaid;  // what it last answered (or why not)
    bool directoryOk = true;
    bool fetching = false;
    bool hostLooking = false;    // a look at this PC's server under way (the Host page)
    ULONGLONG hostAt = 0;        // when the last one came back
    bool hostUp = false;         // its RCON answered last time
    int botLevel = -1;           // the Bots button's difficulty (botlevels.h), -1 none chosen: the instance's remembered one when it has one
    hostgame::Game game;         // what the server plays, as the instance's files said at the last look
    std::vector<std::string> mapfiles;  // fun-bots' "<level>_<mode>" with paths, the game's own levels' when it isn't there
    bool ready = false;          // this PC has all it needs (ready.h): the header's checkmark, else its X
    HWND readyTip = nullptr;     // what that icon means, when pointed at
    unsigned hostChange = 0;     // counts the page's own changes: a look begun before one says what was
    bool hostListed = false;     // it reports to a VR directory
    bool hostBusy = false;       // something answers or listens on the server's admin port: its ports and folder are left alone
    bool gameSetting = false;    // vu-server.ps1 game under way: its buttons wait for what it says
    bool botPicked = false;      // clicked here: kept over the instance's file till that file says the same (vu-server.ps1 writes it a moment later)
    ready::Step step = ready::Step::kWait;  // the Host page's big button: what it does now
    bool settingUp = false;      // vu-server.ps1 easy under way
    bool updating = false;       // the releases asked, or the installer on its way
    bool hostScripts = false;    // server\host.ps1 found (beside the launcher or in the repository)
    std::filesystem::path shot;  // --shot
    std::vector<std::array<std::wstring, 3>> changes;  // --change <section> <key> <value>: given as if typed on the Settings page
    bool save = false;                                  // --save: then Save pressed
    HBITMAP backdrop = nullptr;       // the window as Paint last drew it (the wallpaper, the panels), before the controls
    HBRUSH backdropBrush = nullptr;   // it as a pattern brush: the captions and buttons fill from it, so the wallpaper shows round them
    bool tray = false;                // the icon in the notification area is up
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

int PageOf(int control) { return control >= 1100 && control < 1900 ? control / 100 - 11 : -1; }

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

std::filesystem::path InstancePath();
bool WriteWhole(const std::filesystem::path& path, const std::string& text);
std::filesystem::path VuClient();

// [together] directory= in bf3vr.ini; without one, the directory this PC's own server reports to (serverlist::HostDirectory), so a host's
// Together page lists its own directory with nothing typed.
std::wstring ReadDirectoryAddress() {
    wchar_t value[512]{};
    GetPrivateProfileStringW(L"together", L"directory", L"", value, 512, Ini().c_str());
    if (value[0])
        return value;
    const std::filesystem::path instance = InstancePath();
    if (instance.empty())
        return {};
    std::ifstream file(instance / L"Admin" / L"bfvr-directory.txt", std::ios::binary);
    if (!file)
        return {};
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return Widen(serverlist::HostDirectory(text));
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

// ---- The Together page: a server browser ----
// The directory's servers and the player's invites in one table (serverlist::Merge), searched, filtered and sorted by any column as a game's
// server browser is; the selected server's details and Join under it. Colours are the theme's: the ListView is dark (its scroll bars through
// Windows' dark Explorer theme), its rows and its header drawn here.

constexpr serverlist::Column kColumns[] = {serverlist::Column::kName, serverlist::Column::kMap,  serverlist::Column::kMode,
                                           serverlist::Column::kPlayers, serverlist::Column::kVr, serverlist::Column::kBots,
                                           serverlist::Column::kAccess, serverlist::Column::kVersion};
constexpr int kColumnCount = static_cast<int>(std::size(kColumns));
constexpr int kColumnShare[kColumnCount] = {22, 16, 17, 11, 6, 7, 12, 9};  // of the table's width, the last takes what is left
constexpr bool kColumnCentred[kColumnCount] = {false, false, false, true, true, true, false, true};
constexpr ULONGLONG kStaleAfter = 15000;  // the page asks the directory again when its answer is this old (ms)
// (Not as literals: without /utf-8 the compiler reads this file as the ANSI code page, and a literal middle dot came out as two letters.)
constexpr wchar_t kDot[] = {L' ', 0x00B7, L' ', 0};
constexpr wchar_t kArrowDown[] = {0x25BE, 0}, kArrowUp[] = {0x25B4, 0};

HWND ListOf(HWND dialog) { return GetDlgItem(dialog, IDC_T_LIST); }

int InviteOf(const std::string& guid) {
    for (size_t v = 0; v < app.invites.size(); ++v)
        if (app.invites[v].link.guid == guid)
            return static_cast<int>(v);
    return -1;
}

const serverlist::Entry* Selected(HWND dialog) {
    const int i = ListView_GetNextItem(ListOf(dialog), -1, LVNI_SELECTED);
    return i >= 0 && i < static_cast<int>(app.rows.size()) ? &app.rows[static_cast<size_t>(i)] : nullptr;
}

bool Joinable(const serverlist::Entry& e) { return e.invited || (e.listed && e.server.join == "open"); }

void UpdateButtons(HWND dialog) {
    const serverlist::Entry* e = Selected(dialog);
    EnableWindow(GetDlgItem(dialog, IDC_T_JOIN), e && Joinable(*e) && Exists(Beside(L"join.ps1")));
    EnableWindow(GetDlgItem(dialog, IDC_T_REMOVE), e && e->invited);
}

// The toolbar's line: how many servers, how old the answer is, or why there is none.
void ShowStatus(HWND dialog) {
    std::wstring text;
    Tone tone = Tone::kNormal;
    if (app.directory.empty()) {
        text = L"No directory: Settings";
    } else if (app.fetching && app.fetchedAt == 0) {
        text = L"Asking the directory...";
    } else if (!app.directoryOk) {
        text = Widen(app.directorySaid), tone = Tone::kBad;
    } else {
        const size_t listed = app.servers.size();
        text = std::to_wstring(listed) + (listed == 1 ? L" server" : L" servers");
        if (app.rows.size() != app.total)
            text = std::to_wstring(app.rows.size()) + L" of " + std::to_wstring(app.total) + L" shown";
        const ULONGLONG age = (GetTickCount64() - app.fetchedAt) / 1000;
        text += kDot + (app.fetching ? std::wstring(L"asking") : age < 2 ? std::wstring(L"now") : std::to_wstring(age) + L" s ago");
    }
    Show(dialog, IDC_T_DIR, text, tone);
}

void ShowSelected(HWND dialog) {
    const serverlist::Entry* e = Selected(dialog);
    UpdateButtons(dialog);
    if (!e) {
        Show(dialog, IDC_T_SEL, app.rows.empty() ? L"" : L"Pick a server in the list: a double-click joins it.", Tone::kNormal);
        return;
    }
    using serverlist::Cell;
    using serverlist::Column;
    const serverlist::Server& s = e->server;
    std::string first = Cell(*e, Column::kName), second;
    if (e->listed) {
        first += "  \xc2\xb7  " + Cell(*e, Column::kMap) + ", " + Cell(*e, Column::kMode);
        second = std::to_string(s.players) + (s.max > 0 ? " of " + std::to_string(s.max) : "") + " players (" + std::to_string(s.vr) + " in VR), " +
                 std::to_string(s.bots) + (s.bots == 1 ? " bot" : " bots") + "  \xc2\xb7  bfvr-sync " + Cell(*e, Column::kVersion) + "  \xc2\xb7  ";
        second += s.join == "open" ? "open: anyone may join" : e->invited ? "invite-only: your invite is kept" : "invite-only: add the host's link";  // (the longer "paste its host's link below" wrapped and was cut, 2026-12-14)
    } else {
        const int v = InviteOf(s.guid);
        if (e->seen > 0) {
            first += "  \xc2\xb7  last " + Cell(*e, Column::kMap) + ", " + Cell(*e, Column::kMode);
            second = "Not in the directory now  \xc2\xb7  last seen " + serverlist::Ago(e->seen, static_cast<long long>(std::time(nullptr))) +
                     " with " + std::to_string(s.players) + " players (" + std::to_string(s.vr) + " in VR)";
        } else {
            second = (v >= 0 ? serverlist::Shown(app.invites[static_cast<size_t>(v)].link) : std::string("vu://join/...")) +
                     "  \xc2\xb7  not in the directory now: it may be down";
        }
    }
    Show(dialog, IDC_T_SEL, Widen(first + "\r\n" + second), e->listed || e->invited ? Tone::kNormal : Tone::kBad);
}

// The table again from app.servers and app.invites: merged, searched, filtered, sorted. The selection stays on the same server.
void FillList(HWND dialog) {
    const HWND list = ListOf(dialog);
    const serverlist::Entry* before = Selected(dialog);
    const std::string keep = before ? before->server.guid : std::string();

    std::vector<serverlist::Known> known;
    for (const invites::Invite& v : app.invites)
        known.push_back({v.link.guid, v.name, v.last, v.seen});
    std::vector<serverlist::Entry> all = serverlist::Merge(app.servers, known);
    app.total = all.size();
    app.rows.clear();
    for (serverlist::Entry& e : all)
        if (serverlist::Matches(e, app.search, app.vrOnly))
            app.rows.push_back(std::move(e));
    std::stable_sort(app.rows.begin(), app.rows.end(),
                     [](const serverlist::Entry& a, const serverlist::Entry& b) { return serverlist::Less(a, b, app.sortColumn, app.sortDown); });

    app.filling = true;
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(list);
    int select = -1;
    for (size_t r = 0; r < app.rows.size(); ++r) {
        const serverlist::Entry& e = app.rows[r];
        for (int c = 0; c < kColumnCount; ++c) {
            std::wstring text = Widen(serverlist::Cell(e, kColumns[c]));
            LVITEMW item{};
            item.iItem = static_cast<int>(r), item.iSubItem = c, item.pszText = text.data();
            item.mask = LVIF_TEXT;
            if (c == 0)
                ListView_InsertItem(list, &item);
            else
                ListView_SetItem(list, &item);
        }
        if (!keep.empty() && e.server.guid == keep)
            select = static_cast<int>(r);
    }
    if (select < 0 && keep.empty() && !app.rows.empty())
        select = 0;  // (the first server picked, so its details and Join are ready)
    if (select >= 0) {
        ListView_SetItemState(list, select, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(list, select, FALSE);
    }
    ListView_SetColumnWidth(list, kColumnCount - 1, LVSCW_AUTOSIZE_USEHEADER);  // (the last column to the edge, scroll bar or not)
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(list, nullptr, TRUE);
    app.filling = false;
    ShowStatus(dialog);
    ShowSelected(dialog);
}

void SortBy(HWND dialog, int column) {
    if (column < 0 || column >= kColumnCount)
        return;
    const serverlist::Column c = kColumns[column];
    if (c == app.sortColumn) {
        app.sortDown = !app.sortDown;
    } else {
        app.sortColumn = c;
        app.sortDown = kColumnCentred[column];  // (counts start with the most, names from A)
    }
    FillList(dialog);
    InvalidateRect(ListView_GetHeader(ListOf(dialog)), nullptr, TRUE);
}

// The header: the chrome's colour, small capitals as the page's labels, the sorted column's arrow in the accent.
LRESULT DrawHeader(HWND header, NMCUSTOMDRAW& draw) {
    switch (draw.dwDrawStage) {
    case CDDS_PREPAINT: {
        RECT all{};
        GetClientRect(header, &all);
        FillRect(draw.hdc, &all, theme::brush(theme::surface::chrome));
        return CDRF_NOTIFYITEMDRAW;
    }
    case CDDS_ITEMPREPAINT: {
        const int c = static_cast<int>(draw.dwItemSpec);
        RECT cell = draw.rc;
        FillRect(draw.hdc, &cell, theme::brush(theme::surface::chrome));
        if (c < 0 || c >= kColumnCount)
            return CDRF_SKIPDEFAULT;
        std::wstring name = Widen(serverlist::ColumnName(kColumns[c]));
        CharUpperBuffW(name.data(), static_cast<DWORD>(name.size()));
        const bool sorted = kColumns[c] == app.sortColumn;
        const HGDIOBJ old = SelectObject(draw.hdc, theme::get(theme::font::label));
        SetBkMode(draw.hdc, TRANSPARENT);
        SetTextColor(draw.hdc, sorted ? theme::color::text : theme::color::muted);
        RECT words = cell;
        InflateRect(&words, -theme::scale(6), 0);
        const int arrow = sorted ? theme::scale(10) : 0;
        if (kColumnCentred[c])
            words.right -= arrow / 2, words.left += arrow / 2;
        else
            words.right -= arrow;
        DrawTextW(draw.hdc, name.c_str(), -1, &words, (kColumnCentred[c] ? DT_CENTER : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        if (sorted) {
            RECT measured = words;
            DrawTextW(draw.hdc, name.c_str(), -1, &measured, DT_CALCRECT | DT_SINGLELINE);
            const int width = measured.right - measured.left;
            const int left = kColumnCentred[c] ? (words.left + words.right + width) / 2 + theme::scale(3) : words.left + width + theme::scale(4);
            RECT mark{left, cell.top, left + arrow, cell.bottom};
            SetTextColor(draw.hdc, theme::color::accent);
            DrawTextW(draw.hdc, app.sortDown ? kArrowDown : kArrowUp, -1, &mark, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
        RECT line{cell.left, cell.bottom - theme::scale(1), cell.right, cell.bottom};
        SetDCBrushColor(draw.hdc, sorted ? theme::color::accent : theme::color::border);
        FillRect(draw.hdc, &line, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        SelectObject(draw.hdc, old);
        return CDRF_SKIPDEFAULT;
    }
    default: return CDRF_DODEFAULT;
    }
}

LRESULT CALLBACK ListProc(HWND list, UINT message, WPARAM wparam, LPARAM lparam, UINT_PTR, DWORD_PTR) {
    if (message == WM_NOTIFY) {
        auto& note = *reinterpret_cast<NMHDR*>(lparam);
        if (note.hwndFrom == ListView_GetHeader(list) && note.code == NM_CUSTOMDRAW)
            return DrawHeader(note.hwndFrom, *reinterpret_cast<NMCUSTOMDRAW*>(lparam));
    }
    if (message == WM_NCDESTROY)
        RemoveWindowSubclass(list, ListProc, 1);
    return DefSubclassProc(list, message, wparam, lparam);
}

void SizeColumns(HWND dialog) {
    const HWND list = ListOf(dialog);
    RECT area{};
    GetClientRect(list, &area);
    const int width = area.right - area.left - GetSystemMetrics(SM_CXVSCROLL);
    for (int c = 0; c + 1 < kColumnCount; ++c)
        ListView_SetColumnWidth(list, c, width * kColumnShare[c] / 100);
    ListView_SetColumnWidth(list, kColumnCount - 1, LVSCW_AUTOSIZE_USEHEADER);
}

void InitList(HWND dialog) {
    const HWND list = ListOf(dialog);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SetWindowTheme(list, L"DarkMode_Explorer", nullptr);  // (dark scroll bars; Windows without it keeps its own)
    ListView_SetBkColor(list, theme::color::surface);
    ListView_SetTextBkColor(list, theme::color::surface);
    ListView_SetTextColor(list, theme::color::text);
    for (int c = 0; c < kColumnCount; ++c) {
        std::wstring name = Widen(serverlist::ColumnName(kColumns[c]));
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_FMT | LVCF_WIDTH | LVCF_SUBITEM;
        column.fmt = kColumnCentred[c] ? LVCFMT_CENTER : LVCFMT_LEFT;
        column.cx = 60, column.pszText = name.data(), column.iSubItem = c;
        ListView_InsertColumn(list, c, &column);
    }
    // Taller rows than the font's own, as a browser's: a 1-pixel-wide image list sets the row height.
    if (HIMAGELIST rows = ImageList_Create(1, theme::scale(24), ILC_COLOR32, 0, 0))
        ListView_SetImageList(list, rows, LVSIL_SMALL);  // (the list owns it: LVS_SHAREIMAGELISTS isn't set)
    SetWindowSubclass(list, ListProc, 1, 0);
    SizeColumns(dialog);
    SendDlgItemMessageW(dialog, IDC_T_SEARCH, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Search servers, maps, modes"));
    SendDlgItemMessageW(dialog, IDC_H_PASS, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"12 or more letters and digits"));
    SendDlgItemMessageW(dialog, IDC_T_LINK, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Paste an invite link (vu://join/...)"));
}

// The rows, each painted whole here (the dark theme paints its own grey selection over any colour custom draw asks for): the selected one in
// the accent, the one under the mouse raised, every other one a shade lighter; VR players in the accent, invites not seen muted. The empty
// table says why it is empty.
LRESULT DrawRows(NMLVCUSTOMDRAW& draw) {
    switch (draw.nmcd.dwDrawStage) {
    case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
    case CDDS_ITEMPREPAINT: {
        const HWND list = draw.nmcd.hdr.hwndFrom;
        const int r = static_cast<int>(draw.nmcd.dwItemSpec);
        if (r < 0 || r >= static_cast<int>(app.rows.size()))
            return CDRF_DODEFAULT;
        const serverlist::Entry& e = app.rows[static_cast<size_t>(r)];
        const bool selected = ListView_GetItemState(list, r, LVIS_SELECTED) != 0;
        const bool hot = (draw.nmcd.uItemState & CDIS_HOT) != 0;
        RECT row{};
        ListView_GetItemRect(list, r, &row, LVIR_BOUNDS);
        SetDCBrushColor(draw.nmcd.hdc, selected ? theme::color::accent : hot ? theme::color::raised : r % 2 ? RGB(33, 36, 40) : theme::color::surface);
        FillRect(draw.nmcd.hdc, &row, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        const HGDIOBJ old = SelectObject(draw.nmcd.hdc, reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0)));
        SetBkMode(draw.nmcd.hdc, TRANSPARENT);
        for (int c = 0; c < kColumnCount; ++c) {
            RECT cell{};
            ListView_GetSubItemRect(list, r, c, LVIR_BOUNDS, &cell);
            if (c == 0)
                cell.right = cell.left + ListView_GetColumnWidth(list, 0);  // (subitem 0's bounds are the whole row's)
            InflateRect(&cell, -theme::scale(6), 0);
            const serverlist::Column column = kColumns[c];
            SetTextColor(draw.nmcd.hdc, selected                                                              ? theme::color::on_accent
                                        : !e.listed                                                           ? theme::color::muted
                                        : column == serverlist::Column::kVr && e.server.vr > 0                ? theme::color::accent
                                        : column == serverlist::Column::kAccess && !Joinable(e)               ? theme::color::muted
                                        : column == serverlist::Column::kBots || column == serverlist::Column::kVersion ? theme::color::muted
                                                                                                              : theme::color::text);
            const std::wstring text = Widen(serverlist::Cell(e, column));
            DrawTextW(draw.nmcd.hdc, text.c_str(), -1, &cell,
                      (kColumnCentred[c] ? DT_CENTER : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        SelectObject(draw.nmcd.hdc, old);
        return CDRF_SKIPDEFAULT;
    }
    case CDDS_POSTPAINT: {
        // Below the last row the dark Explorer theme draws its column dividers down to the bottom (seen in the --shot of an empty table):
        // that space is painted the table's own colour, as a game's browser leaves it.
        const HWND list = draw.nmcd.hdr.hwndFrom;
        RECT below{};
        GetClientRect(list, &below);
        RECT head{};
        GetWindowRect(ListView_GetHeader(list), &head);
        below.top += head.bottom - head.top;
        const int count = ListView_GetItemCount(list);
        if (count > 0) {
            RECT last{};
            ListView_GetItemRect(list, count - 1, &last, LVIR_BOUNDS);
            below.top = std::max(below.top, last.bottom);
        }
        if (below.bottom > below.top) {
            SetDCBrushColor(draw.nmcd.hdc, theme::color::surface);
            FillRect(draw.nmcd.hdc, &below, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        }
        if (app.rows.empty()) {
            RECT area = below;
            InflateRect(&area, -theme::scale(24), 0);
            const wchar_t* why = app.total > 0 ? L"Nothing matches the search or the filter."
                                 : app.directory.empty()
                                     ? L"No servers yet. Set your group's VR directory under Settings, or paste a host's invite link below."
                                 : app.fetching || app.fetchedAt == 0 ? L"Asking the VR directory..."
                                 : !app.directoryOk ? L"The VR directory didn't answer: Refresh, or check its address under Settings. Invites you add show here too."
                                                    : L"No VR server is up in the directory now. Invites you add show here too.";
            const HGDIOBJ old = SelectObject(draw.nmcd.hdc, theme::get(theme::font::body));
            SetBkMode(draw.nmcd.hdc, TRANSPARENT);
            SetTextColor(draw.nmcd.hdc, theme::color::muted);
            DrawTextW(draw.nmcd.hdc, why, -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            SelectObject(draw.nmcd.hdc, old);
        }
        return CDRF_DODEFAULT;
    }
    default: return CDRF_DODEFAULT;
    }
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
    // The search and the filter let it go so the new invite shows, selected.
    app.search.clear(), app.vrOnly = false;
    SetDlgItemTextW(dialog, IDC_T_SEARCH, L"");
    theme::set_checked(GetDlgItem(dialog, IDC_T_VRONLY), false);
    InvalidateRect(GetDlgItem(dialog, IDC_T_VRONLY), nullptr, TRUE);
    FillList(dialog);
    for (size_t r = 0; r < app.rows.size(); ++r)
        if (app.rows[r].server.guid == v.link.guid) {
            ListView_SetItemState(ListOf(dialog), -1, 0, LVIS_SELECTED);
            ListView_SetItemState(ListOf(dialog), static_cast<int>(r), LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(ListOf(dialog), static_cast<int>(r), FALSE);
        }
    Show(dialog, IDC_MESSAGE, Widen("Kept: " + v.name + " (" + serverlist::Shown(v.link) + ")."), Tone::kGood);
}

void ForgetInvite(HWND dialog) {
    const serverlist::Entry* e = Selected(dialog);
    const int v = e ? InviteOf(e->server.guid) : -1;
    if (v < 0) {
        Say(dialog, L"Pick an invited server to forget (a server the directory lists without your invite has nothing kept).");
        return;
    }
    const std::string name = app.invites[static_cast<size_t>(v)].name;
    if (MessageBoxW(dialog, Widen("Forget the invite for " + name + "? Its host would have to send the link again.").c_str(), L"BF3 VR launcher",
                    MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    app.invites.erase(app.invites.begin() + v);
    std::string why;
    if (!invites::Save(invites::DefaultPath(), app.invites, &why))
        Fail(dialog, Widen("Not saved: " + why + "."));
    else
        Say(dialog, Widen("Forgot " + name + "."));
    FillList(dialog);
}

void Join(HWND dialog) {
    const serverlist::Entry* e = Selected(dialog);
    if (!e) {
        Say(dialog, L"Pick a server in the list first.");
        return;
    }
    serverlist::Link link;
    const int v = InviteOf(e->server.guid);
    if (v >= 0) {
        link = app.invites[static_cast<size_t>(v)].link;
    } else if (e->listed && e->server.join == "open") {
        link.guid = e->server.guid;
    } else {
        Fail(dialog, L"That server is invite-only: ask its host for the invite link and paste it below.");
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

// ---- The Host page: the server on this PC ----
// server/vu-server.ps1's instance (Documents\Battlefield 3\Server, or [host] instance= in bf3vr.ini), read over RCON on 127.0.0.1 (hosting.h) every
// few seconds while the page is shown, off the window's thread. Start runs server\host.ps1 in its own window; the game's buttons and Stop run vu-server.ps1
// hidden and show its last line; the invite link goes to the clipboard. Passwords are read from Startup.txt for the login and the comparison, never
// shown, logged or kept past the look (SAFETY.md 3).

constexpr ULONGLONG kHostEvery = 3000;

std::filesystem::path InstancePath() {
    wchar_t value[MAX_PATH]{};
    GetPrivateProfileStringW(L"host", L"instance", L"", value, MAX_PATH, Ini().c_str());
    if (value[0])
        return value;
    PWSTR documents = nullptr;
    std::filesystem::path path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &documents)))
        path = std::filesystem::path(documents) / L"Battlefield 3" / L"Server";
    CoTaskMemFree(documents);
    return path;
}

// server\<name>: beside the launcher (a host's folder), or the repository's when the launcher runs from its build\ folder.
std::filesystem::path ServerScript(const wchar_t* name) {
    for (const std::filesystem::path& base : {app.dir / L"server", app.dir.parent_path() / L"server"})
        if (Exists(base / name))
            return base / name;
    return {};
}

std::string ReadText(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

void Wipe(std::string& secret) {
    if (!secret.empty())
        SecureZeroMemory(secret.data(), secret.size());
    secret.clear();
}

struct HostLook {
    std::filesystem::path instance;
    bool setUp = false, key = false, guid = false, vu = false;
    bool vr = false;  // ModList.txt loads bfvr-sync: vu-server.ps1 easy got to its end
    hosting::Answers rcon;
    hosting::Info info;
    hosting::Sync sync;
    hosting::Password password = hosting::Password::kUnknown;
    std::string directory;  // bfvr.sync directory's status line (never the token: the server mod doesn't answer it)
    int health = -1;        // vars.soldierHealth as the server answered (after the rules were applied); -1 not known
    hostgame::Game game;    // the instance's files (hostgame.h)
    std::vector<std::string> mapfiles;
    std::string applied;    // the rules this look sent (empty: none differed), or why they couldn't be
    bool passworded = true;  // Startup.txt has a game password
    unsigned change = 0;     // app.hostChange as the look began
};

// [host] soldier_health, recoil and bot_health from bf3vr.ini (the Host page's Game rules): the rules this PC's server is held to.
hosting::Rules WantedRules() {
    wchar_t value[64]{};
    hosting::Rules r;
    GetPrivateProfileStringW(L"host", L"soldier_health", L"100", value, 64, Ini().c_str());
    r.health = _wtoi(value);
    GetPrivateProfileStringW(L"host", L"recoil", L"1", value, 64, Ini().c_str());
    r.recoil = _wtof(value);
    GetPrivateProfileStringW(L"host", L"bot_health", L"100", value, 64, Ini().c_str());
    r.botHealth = _wtoi(value);
    GetPrivateProfileStringW(L"host", L"suppression", L"0.2", value, 64, Ini().c_str());
    r.suppression = _wtof(value);
    GetPrivateProfileStringW(L"host", L"game_recoil", L"0", value, 64, Ini().c_str());
    r.gameKick = _wtof(value);
    GetPrivateProfileStringW(L"host", L"spread", L"0", value, 64, Ini().c_str());
    r.spread = _wtof(value);
    GetPrivateProfileStringW(L"host", L"recoil_aim", L"1", value, 64, Ini().c_str());
    r.aimShare = _wtof(value);
    GetPrivateProfileStringW(L"host", L"suppression_blur", L"0", value, 64, Ini().c_str());
    r.blur = _wtof(value);
    return hosting::ClampRules(r);
}

// Runs off the window's thread.
std::unique_ptr<HostLook> LookAtHost(std::filesystem::path instance) {
    auto look = std::make_unique<HostLook>();
    look->instance = instance;
    std::error_code error;
    const std::filesystem::path startupFile = instance / L"Admin" / L"Startup.txt";
    look->setUp = !instance.empty() && std::filesystem::exists(startupFile, error);
    look->key = std::filesystem::file_size(instance / L"server.key", error) > 0 && !error;
    look->guid = std::filesystem::exists(instance / L"server-guid.txt", error);
    look->vu = Running(L"vu.exe") || Running(L"vu.com");
    if (!look->setUp)
        return look;
    look->vr = ReadText(instance / L"Admin" / L"ModList.txt").find("bfvr-sync") != std::string::npos;
    look->game = hostgame::Read(ReadText(instance / L"Admin" / L"MapList.txt"), ReadText(instance / L"Admin" / L"bfvr-game.txt"));
    for (std::filesystem::directory_iterator it(instance / L"Admin" / L"Mods" / L"fun-bots" / L"mapfiles", error), end; !error && it != end;
         it.increment(error)) {
        std::error_code one;  // (an empty one has no paths: vu-server.ps1's Get-BotModes)
        if (it->path().extension() == L".map" && it->file_size(one) >= 2048 && !one)
            look->mapfiles.push_back(it->path().stem().string());
    }
    if (look->mapfiles.empty())
        for (const char* level : {"MP_001", "MP_003", "MP_007", "MP_011", "MP_012", "MP_013", "MP_017", "MP_018", "MP_Subway"})
            for (const char* mode : {"ConquestLarge0", "RushLarge0", "TeamDeathMatch0"})
                look->mapfiles.push_back(std::string(level) + "_" + mode);
    std::string startup = ReadText(startupFile);
    std::string admin = hosting::StartupValue(startup, "admin.password"), game = hosting::StartupValue(startup, "vars.gamePassword");
    look->passworded = !game.empty();
    Wipe(startup);
    const auto port = static_cast<unsigned short>(look->game.adminPort);  // (47200 unless the Advanced page moved it)
    if (!admin.empty() && admin.rfind("CHANGE_ME", 0) != 0) {
        look->rcon = hosting::Query(port, admin,
                                    {{"serverInfo"}, {"vars.gamePassword"}, {"bfvr.sync", "status"}, {"bfvr.sync", "directory"}, {"vars.soldierHealth"}});
        if (look->rcon.ok && look->rcon.words.size() == 5) {
            look->info = hosting::ParseServerInfo(look->rcon.words[0]);
            look->password = hosting::ComparePassword(look->rcon.words[1], game);
            for (std::string& word : look->rcon.words[1])
                Wipe(word);
            look->sync = hosting::ParseSyncStatus(look->rcon.words[2]);
            if (look->rcon.words[3].size() >= 2 && look->rcon.words[3][0] == "OK")
                look->directory = look->rcon.words[3][1];
            look->health = hosting::ParseHealth(look->rcon.words[4]);
            // The rules held: what differs sent now, the server's answer to each kept (the next look reads them back).
            const hosting::Rules want = WantedRules();
            const auto commands = hosting::RuleCommands(want, look->health, look->sync.recoil, look->sync.botHealth, look->sync.suppression,
                                                        look->sync.gameKick, look->sync.spread, look->sync.aimShare, look->sync.blur);
            if (!commands.empty()) {
                const hosting::Answers set = hosting::Query(port, admin, commands);
                for (size_t i = 0; i < commands.size(); ++i) {
                    const bool ok = set.ok && i < set.words.size() && !set.words[i].empty() && set.words[i][0] == "OK";
                    const bool health = commands[i][0] == "vars.soldierHealth";
                    const bool bots = !health && commands[i].size() > 1 && commands[i][1] == "bothealth";
                    const bool supp = !health && commands[i].size() > 1 && commands[i][1] == "suppression";
                    const bool kick = !health && commands[i].size() > 1 && commands[i][1] == "gamekick";
                    const bool spread = !health && commands[i].size() > 1 && commands[i][1] == "spread";
                    const bool aim = !health && commands[i].size() > 1 && commands[i][1] == "recoilaim";
                    const bool blur = !health && commands[i].size() > 1 && commands[i][1] == "suppressblur";
                    const std::string what = health ? hosting::RulesLine(want.health, -1)
                                             : bots ? hosting::RulesLine(-1, -1, want.botHealth)
                                             : supp ? hosting::RulesLine(-1, -1, -1, want.suppression)
                                             : kick ? hosting::RulesLine(-1, -1, -1, -1, want.gameKick)
                                             : spread ? hosting::RulesLine(-1, -1, -1, -1, -1, want.spread)
                                             : aim ? hosting::RulesLine(-1, -1, -1, -1, -1, -1, want.aimShare)
                                             : blur ? hosting::RulesLine(-1, -1, -1, -1, -1, -1, -1, want.blur)
                                                    : hosting::RulesLine(-1, want.recoil);
                    const std::string answer = i < set.words.size() && !set.words[i].empty() ? set.words[i][0] : set.why;
                    look->applied += (look->applied.empty() ? "" : ", ") + what + (ok ? "" : " refused (" + answer + ")");
                    if (ok && health)
                        look->health = want.health;
                    else if (ok && bots)
                        look->sync.botHealth = want.botHealth;
                    else if (ok && supp)
                        look->sync.suppression = want.suppression;
                    else if (ok && kick)
                        look->sync.gameKick = want.gameKick;
                    else if (ok && spread)
                        look->sync.spread = want.spread;
                    else if (ok && aim)
                        look->sync.aimShare = want.aimShare;
                    else if (ok && blur)
                        look->sync.blur = want.blur;
                    else if (ok)
                        look->sync.recoil = want.recoil;
                }
            }
        }
    } else {
        look->rcon.why = "no admin.password in Startup.txt (server\\vu-server.ps1 setup makes one)";
    }
    Wipe(admin);
    Wipe(game);
    return look;
}

void StartHostLook(HWND dialog) {
    if (app.hostLooking)
        return;
    app.hostLooking = true;
    std::thread([dialog, instance = InstancePath(), change = app.hostChange] {
        HostLook* look = LookAtHost(instance).release();
        look->change = change;
        if (!PostMessageW(dialog, kHostMessage, 0, reinterpret_cast<LPARAM>(look)))
            delete look;
    }).detach();
}

std::string Uptime(long seconds) {
    if (seconds < 0)
        return "";
    if (seconds < 3600)
        return std::to_string(seconds / 60) + " min";
    return std::to_string(seconds / 3600) + " h " + std::to_string(seconds % 3600 / 60) + " min";
}

void ShowGameButtons(HWND dialog, bool on) {
    const std::string tickets = "Tickets: " + std::to_string(app.game.tickets) + "%", bots = "Number of bots: " + std::to_string(app.game.bots);
    SetWindowTextW(GetDlgItem(dialog, IDC_H_MAP), Widen(serverlist::MapName(app.game.map)).c_str());
    SetWindowTextW(GetDlgItem(dialog, IDC_H_MODE), Widen(serverlist::ModeName(app.game.mode)).c_str());
    SetWindowTextW(GetDlgItem(dialog, IDC_H_TICKETS), Widen(tickets).c_str());
    SetWindowTextW(GetDlgItem(dialog, IDC_H_COUNT), Widen(bots).c_str());
    for (const int id : {IDC_H_MAP, IDC_H_MODE, IDC_H_TICKETS, IDC_H_COUNT})
        EnableWindow(GetDlgItem(dialog, id), on);
}

void ShowPassword(HWND dialog, bool setUp, bool on);
void RunHidden(HWND dialog, const std::filesystem::path& script, const std::wstring& arguments, bool say = true);

void ShowHost(HWND dialog, const HostLook& look) {
    using hosting::Password;
    app.hostUp = look.rcon.ok;
    app.hostBusy = look.rcon.ok || look.rcon.listening;
    app.hostListed = look.rcon.ok && look.directory.rfind("directory ", 0) == 0 && look.directory.rfind("directory off", 0) != 0;
    ShowPassword(dialog, look.setUp, look.passworded);
    app.hostScripts = !ServerScript(L"host.ps1").empty();
    const std::string dot = "  \xc2\xb7  ";
    // State
    if (!look.setUp)
        Show(dialog, IDC_H_STATE, L"No server yet: press Set up server. It needs a free key from Venice Unleashed.", Tone::kNormal);
    else if (!look.rcon.ok && !look.rcon.listening && (!look.key || !look.vr))
        Show(dialog, IDC_H_STATE, L"Not finished yet: press Set up server.", Tone::kNormal);
    else if (look.rcon.ok) {
        // (Its second line: the rules it's held to, [host] in Settings, as the server says them, and what this look changed.)
        const std::string rules = hosting::RulesLine(look.health, look.sync.recoil, look.sync.botHealth, look.sync.suppression, look.sync.gameKick,
                                                     look.sync.spread, look.sync.aimShare, look.sync.blur);
        std::string second = rules.empty() && look.applied.empty() ? "" : "\r\n" + rules;
        if (!look.applied.empty())
            second += (rules.empty() ? "" : dot) + "set now: " + look.applied;
        Show(dialog, IDC_H_STATE,
             Widen("Running: " + look.info.name + (look.info.uptime >= 0 ? dot + "up " + Uptime(look.info.uptime) : "") + second), Tone::kGood);
    }
    else if (look.rcon.listening || look.vu)
        Show(dialog, IDC_H_STATE, Widen(look.rcon.listening ? "Starting, or not answering: " + look.rcon.why
                                                             : "Stopped (Venice Unleashed is open: the client, or a server still loading)"),
             Tone::kNormal);
    else
        Show(dialog, IDC_H_STATE, L"Stopped", Tone::kNormal);
    // Game
    std::wstring game;
    if (look.rcon.ok) {
        game = Widen(hosting::GameLine(look.info, look.sync));
        if (look.sync.known && !look.sync.version.empty())
            game += Widen(dot + "bfvr-sync " + look.sync.version);
    }
    Show(dialog, IDC_H_GAME, game.empty() ? L"-" : game, Tone::kNormal);
    // Safety: the live password against Startup.txt's, never shown (vu-server.ps1 status' verdict)
    std::wstring safe = L"-";
    Tone safeTone = Tone::kNormal;
    if (look.rcon.ok) {
        switch (look.password) {
        case Password::kAsStartup: safe = L"Passworded, as in Startup.txt" + Widen(dot) + L"unlisted"; safeTone = Tone::kGood; break;
        case Password::kOther: safe = L"Passworded, but not with Startup.txt's: started from another instance?"; break;
        case Password::kNone:
            // (An entry the directory lists open runs without one on purpose: vu-server.ps1 directory refuses join=open with a password set.)
            if (look.directory.find(" (open), ") != std::string::npos)
                safe = L"No game password: listed open in the VR directory" + Widen(dot) + L"unlisted";
            else
                safe = L"No game password: anyone who finds it can join", safeTone = Tone::kBad;
            break;
        default: safe = L"The password couldn't be read over RCON"; break;
        }
    } else if (look.setUp) {
        safe = look.key ? L"server.key present" : L"No server key yet";
        safeTone = look.key ? Tone::kNormal : Tone::kBad;
    }
    Show(dialog, IDC_H_SAFE, safe, safeTone);
    // Directory
    std::wstring dir = L"-";
    if (look.rcon.ok)
        dir = look.directory.empty() ? L"bfvr-sync didn't say" : Widen(hosting::DirectoryLine(look.directory));
    else if (look.instance.empty())
        dir = L"Documents not found: pick the server's folder under Advanced";
    else if (!app.hostScripts)
        dir = L"server\\host.ps1 isn't beside the launcher: Start and Stop need the server folder";
    else if (look.setUp && !look.guid)
        dir = L"The invite link comes after the first Start session";
    Show(dialog, IDC_H_DIR, dir, Tone::kNormal);

    app.step = ready::Next(look.setUp && look.key && look.vr, look.rcon.ok, look.rcon.listening, look.guid);
    SetWindowTextW(GetDlgItem(dialog, IDC_H_START), app.settingUp ? L"Setting up..." : Widen(ready::StepName(app.step)).c_str());
    EnableWindow(GetDlgItem(dialog, IDC_H_START), app.step == ready::Step::kJoin || (app.step != ready::Step::kWait && app.hostScripts && !app.gameSetting));
    InvalidateRect(GetDlgItem(dialog, IDC_H_START), nullptr, TRUE);
    EnableWindow(GetDlgItem(dialog, IDC_H_ROUND), app.hostScripts && look.rcon.ok && !app.gameSetting);
    EnableWindow(GetDlgItem(dialog, IDC_H_STOP), app.hostScripts && (look.rcon.ok || look.rcon.listening));
    EnableWindow(GetDlgItem(dialog, IDC_H_INVITE), look.setUp && look.guid);
    EnableWindow(GetDlgItem(dialog, IDC_H_FOLDER), look.setUp);
    if (!app.gameSetting) {
        app.game = look.game, app.mapfiles = look.mapfiles;
        ShowGameButtons(dialog, app.hostScripts && look.setUp);
    }
    // The bots' difficulty (#113): the one vu-server.ps1 remembered on this instance, unless one was picked here and the file doesn't say it
    // yet (the look ran before vu-server.ps1 wrote it: the button showed the old one again, 2026-12-21), or the server was down to set it.
    if (!look.instance.empty()) {
        std::ifstream file(look.instance / L"Admin" / L"bfvr-bot-difficulty.txt", std::ios::binary);
        std::string word;
        const int remembered = file >> word ? botlevels::Find(word.c_str()) : -1;
        if (app.botPicked && remembered == app.botLevel)
            app.botPicked = false;
        if (!app.botPicked)
            app.botLevel = remembered;
    }
    SetWindowTextW(GetDlgItem(dialog, IDC_H_BOTS), Widen(botlevels::Label(app.botLevel)).c_str());
    EnableWindow(GetDlgItem(dialog, IDC_H_BOTS), app.hostScripts && look.setUp);
}

// The scripts' -InstancePath, as the page reads it ([host] instance=, or Documents\Battlefield 3\Server).
std::wstring InstanceArgument() {
    std::wstring folder = InstancePath().wstring();
    while (!folder.empty() && folder.back() == L'\\')
        folder.pop_back();  // (a last backslash would take the quote with it)
    return folder.empty() ? L"" : L" -InstancePath \"" + folder + L"\"";
}

// A server script hidden, its output read off the window's thread; its last line comes back as the page's message.
void RunHidden(HWND dialog, const std::filesystem::path& script, const std::wstring& arguments, bool say) {
    if (script.empty())
        return;
    std::thread([dialog, script, say, arguments = arguments + InstanceArgument()] {
        std::wstring said;
        SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
        HANDLE read = nullptr, write = nullptr;
        if (CreatePipe(&read, &write, &inherit, 0)) {
            SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
            std::wstring command = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + script.wstring() + L"\" " + arguments;
            STARTUPINFOW start{sizeof(start)};
            start.dwFlags = STARTF_USESTDHANDLES, start.hStdOutput = write, start.hStdError = write;
            PROCESS_INFORMATION process{};
            const BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, script.parent_path().c_str(),
                                           &start, &process);
            CloseHandle(write);
            std::string out;
            if (ok) {
                char chunk[1024];
                DWORD got = 0;
                while (ReadFile(read, chunk, sizeof(chunk), &got, nullptr) && got > 0 && out.size() < 65536)
                    out.append(chunk, got);
                WaitForSingleObject(process.hProcess, 30000);
                CloseHandle(process.hThread);
                CloseHandle(process.hProcess);
                while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' '))
                    out.pop_back();
                const size_t line = out.find_last_of('\n');
                said = Widen(hostgame::Friendly(line == std::string::npos ? out : out.substr(line + 1)));
                if (said.empty())
                    said = L"Done.";
            } else {
                said = L"!Windows didn't start PowerShell for " + script.filename().wstring() + L".";
            }
            CloseHandle(read);
        } else {
            said = L"!No pipe for the script's output.";
        }
        if (!say)
            return;
        auto* message = new std::wstring(said);
        if (!PostMessageW(dialog, kSaidMessage, 0, reinterpret_cast<LPARAM>(message)))
            delete message;
    }).detach();
}

void StartSession(HWND dialog) {
    const std::filesystem::path script = ServerScript(L"host.ps1");
    if (script.empty()) {
        Fail(dialog, L"server\\host.ps1 isn't beside the launcher or in the repository.");
        return;
    }
    // In its own window that stays open (-NoExit): it says each step, and the directory's own window opens beside it.
    std::wstring command = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -NoExit -File \"" + script.wstring() + L"\"" + InstanceArgument();
    if (app.botLevel >= 0)  // (#113: the Bots button's difficulty; none chosen: host.ps1 sets the instance's remembered one)
        command += L" -Difficulty " + Widen(botlevels::kLevels[app.botLevel]);
    STARTUPINFOW start{sizeof(start)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, script.parent_path().c_str(), &start, &process)) {
        Fail(dialog, L"Windows didn't start PowerShell for host.ps1.");
        return;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    Show(dialog, IDC_MESSAGE, L"Starting. Leave the windows that open alone. In a minute or two the button turns into Join in VR.",
         Tone::kGood);
}

// vu-server.ps1 game <words>: kept on the instance, and set on the server when it runs; its buttons wait for the answer (kSaidMessage), so two
// picks never write the files at once.
void SetGame(HWND dialog, const std::wstring& words) {
    const std::filesystem::path script = ServerScript(L"vu-server.ps1");
    if (script.empty() || app.gameSetting)
        return;
    app.gameSetting = true;
    ShowGameButtons(dialog, false);
    EnableWindow(GetDlgItem(dialog, IDC_H_ROUND), FALSE);
    RunHidden(dialog, script, L"game " + words);
    Say(dialog, words == L"round" ? L"Starting a new round..." : L"Setting the game...");
}

// A game button's choices under it, the one played now ticked; what was picked is set.
void PickGame(HWND dialog, int button) {
    hostgame::Choices choices;
    std::string now;
    const wchar_t* word = L"";
    if (button == IDC_H_MAP) {
        wchar_t folder[MAX_PATH]{};
        DWORD size = sizeof(folder);
        std::vector<bool> owned(10, false);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\EA Games\\Battlefield 3", L"Install Dir", RRF_RT_REG_SZ, nullptr, folder, &size) ==
            ERROR_SUCCESS)
            for (size_t pack = 1; pack < owned.size(); ++pack)
                owned[pack] = Exists(std::filesystem::path(folder) / L"Update" / (L"Xpack" + std::to_wstring(pack)));
        choices = hostgame::Maps(app.mapfiles, owned), now = app.game.map, word = L"map ";
    } else if (button == IDC_H_MODE) {
        choices = hostgame::Modes(app.mapfiles, app.game.map), now = app.game.mode, word = L"mode ";
    } else if (button == IDC_H_TICKETS) {
        for (const int percent : hostgame::kTickets)
            choices.emplace_back(std::to_string(percent), std::to_string(percent) + "%" + (percent == 100 ? " (the game's own)" : ""));
        now = std::to_string(app.game.tickets), word = L"tickets ";
    } else {
        for (const int count : hostgame::kBots)
            choices.emplace_back(std::to_string(count), count ? std::to_string(count) + " bots" + (count > hostgame::kSmoothBots ? " (may lag)" : "") : "No bots");
        now = std::to_string(app.game.bots), word = L"bots ";
    }
    const HMENU menu = CreatePopupMenu();
    for (size_t i = 0; i < choices.size(); ++i)
        AppendMenuW(menu, MF_STRING | (choices[i].first == now ? MF_CHECKED : 0), i + 1, Widen(choices[i].second).c_str());
    RECT at{};
    GetWindowRect(GetDlgItem(dialog, button), &at);
    const UINT picked = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, at.left, at.bottom, 0, dialog, nullptr);
    DestroyMenu(menu);
    if (picked > 0 && picked <= choices.size() && choices[picked - 1].first != now)
        SetGame(dialog, word + Widen(choices[picked - 1].first));
}

// The Bots button (#113): the next difficulty, set at once when the server answers (vu-server.ps1 difficulty, which remembers it on the
// instance), else kept for the next Start (host.ps1 -Difficulty).
void NextBotLevel(HWND dialog) {
    app.botLevel = botlevels::Next(app.botLevel);
    const std::wstring name = Widen(botlevels::kLevels[app.botLevel]);
    SetWindowTextW(GetDlgItem(dialog, IDC_H_BOTS), Widen(botlevels::Label(app.botLevel)).c_str());
    const std::filesystem::path script = ServerScript(L"vu-server.ps1");
    if (script.empty())
        return;
    app.botPicked = true;
    if (app.hostUp) {
        RunHidden(dialog, script, L"difficulty " + name);
        Say(dialog, L"Setting the bots to " + name + L"...");
    } else {
        Say(dialog, L"The bots will be " + name + L" from the next Start.");
    }
}

void StopServer(HWND dialog) {
    const std::filesystem::path script = ServerScript(L"vu-server.ps1");
    if (script.empty())
        return;
    if (MessageBoxW(dialog, L"Stop the server on this PC? Everyone on it is dropped.", L"BF3 VR launcher", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    RunHidden(dialog, script, L"stop");
    Say(dialog, L"Stopping the server (asked first, forced after 15 s)...");
}

// ---- The Host page's game password, and its Advanced page: the instance's folder, the ports ----

void ShowAdvanced(HWND dialog) {
    Show(dialog, IDC_A_FOLDER, InstancePath().wstring(), Tone::kNormal);
    SetWindowTextW(GetDlgItem(dialog, IDC_A_GAMEPORT), std::to_wstring(app.game.gamePort).c_str());
    SetWindowTextW(GetDlgItem(dialog, IDC_A_VUPORT), std::to_wstring(app.game.vuPort).c_str());
    SetWindowTextW(GetDlgItem(dialog, IDC_A_ADMINPORT), std::to_wstring(app.game.adminPort).c_str());
}

void ShowPassword(HWND dialog, bool setUp, bool on) {
    theme::set_checked(GetDlgItem(dialog, IDC_H_PASSON), on);
    EnableWindow(GetDlgItem(dialog, IDC_H_PASSON), setUp);
    for (const int id : {IDC_H_PASS, IDC_H_SETPASS, IDC_H_RANDOM})
        EnableWindow(GetDlgItem(dialog, id), setUp && on);
    // (The box is always empty, as the password is never shown: it says whether there is one.)
    SendDlgItemMessageW(dialog, IDC_H_PASS, EM_SETCUEBANNER, TRUE,
                        reinterpret_cast<LPARAM>(!setUp ? L"Made for you by Set up server" : on ? L"Set. Type here to change it" : L"No password"));
    InvalidateRect(GetDlgItem(dialog, IDC_H_PASSON), nullptr, TRUE);
}

void SetTypedPassword(HWND dialog);

// The game password ("": none) into Startup.txt, and onto the server when it runs (first, so the two never differ); never shown, said or passed to a script.
void SetPassword(HWND dialog, std::string password) {
    const std::filesystem::path file = InstancePath() / L"Admin" / L"Startup.txt";
    std::string startup = ReadText(file);
    std::wstring why;
    const bool off = password.empty();
    if (!off && !hostgame::GoodPassword(password))
        why = L"The password is 12 to 32 letters and digits (a join link can't carry anything else).";
    else if (startup.empty())
        why = L"No server is set up in this folder yet (Startup.txt).";
    if (why.empty() && app.hostUp) {
        std::string admin = hosting::StartupValue(startup, "admin.password");
        const hosting::Answers set = hosting::Query(static_cast<unsigned short>(app.game.adminPort), admin, {{"vars.gamePassword", password}});
        Wipe(admin);
        if (!set.ok || set.words.empty() || set.words[0].empty() || set.words[0][0] != "OK")
            why = L"The running server didn't take it: nothing changed. Stop the server and try again.";
    }
    if (why.empty()) {
        std::string changed = hostgame::WithStartupValue(startup, "vars.gamePassword", password);
        if (!WriteWhole(file, changed))
            why = L"Startup.txt couldn't be written.";
        Wipe(changed);
    }
    Wipe(startup);
    Wipe(password);
    SetWindowTextW(GetDlgItem(dialog, IDC_H_PASS), L"");
    if (!why.empty())
        Fail(dialog, why);
    else {
        ++app.hostChange;
        ShowPassword(dialog, true, !off);
        if (app.hostUp && app.hostListed)  // (the VR directory says open or by invite)
            RunHidden(dialog, ServerScript(L"vu-server.ps1"), L"directory", false);
        if (off)
            Show(dialog, IDC_MESSAGE, L"Game password off: anyone who finds the server can join.", Tone::kBad);
        else
            Show(dialog, IDC_MESSAGE, L"Game password changed. Old invite links no longer work: press Copy invite and send the new one.", Tone::kGood);
    }
    app.hostAt = 0;
}

// The checkbox: off only after the warning (the owner's words, 2027-01-01); on again with the password typed in the box, else a new random one.
void TogglePassword(HWND dialog) {
    if (theme::checked(GetDlgItem(dialog, IDC_H_PASSON))) {
        if (MessageBoxW(dialog,
                        L"BF3 VR Multiplayer is in early development, as such security guarantees and preventions have not been handled yet, be warned."
                        L"\n\nWithout a password, anyone who finds your server can join. Turn the password off?",
                        L"BF3 VR launcher", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES)
            SetPassword(dialog, "");
    } else if (GetWindowTextLengthW(GetDlgItem(dialog, IDC_H_PASS)) > 0) {
        SetTypedPassword(dialog);
    } else {
        std::string password = hosting::RandomPassword();
        if (password.empty())
            Fail(dialog, L"Windows gave no random numbers: type a password instead.");
        else
            SetPassword(dialog, password);
        Wipe(password);
    }
}

void SetTypedPassword(HWND dialog) {
    std::wstring typed = WindowText(dialog, IDC_H_PASS);
    std::string password;
    for (const wchar_t c : typed)
        password.push_back(c < 128 ? static_cast<char>(c) : '?');
    SecureZeroMemory(typed.data(), typed.size() * sizeof(wchar_t));
    if (password.empty())
        Fail(dialog, L"Type the new password first, or press New random one.");
    else
        SetPassword(dialog, password);
    Wipe(password);
}

void SetRandomPassword(HWND dialog) {
    if (MessageBoxW(dialog, L"Make a new random game password? Invite links you sent before stop working.", L"BF3 VR launcher", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    std::string password = hosting::RandomPassword();
    if (password.empty())
        Fail(dialog, L"Windows gave no random numbers: type a password instead.");
    else
        SetPassword(dialog, password);
    Wipe(password);
}

void PickInstance(HWND dialog) {
    if (app.hostBusy) {
        Fail(dialog, L"Stop the server first: the launcher would lose sight of it.");
        return;
    }
    IFileOpenDialog* open = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&open))))
        return;
    open->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    open->SetTitle(L"The server's folder (the one with Admin in it)");
    IShellItem* item = nullptr;
    PWSTR path = nullptr;
    if (SUCCEEDED(open->Show(dialog)) && SUCCEEDED(open->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
        // (The ini is read in the PC's own code page: a name it can't hold would come back as another folder.)
        BOOL lost = FALSE;
        WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, path, -1, nullptr, 0, nullptr, &lost);
        if (lost)
            Fail(dialog, L"That folder's name has letters bf3vr.ini can't keep: pick one with plain letters.");
        else if (!WritePrivateProfileStringW(L"host", L"instance", path, Ini().c_str()))
            Fail(dialog, L"bf3vr.ini couldn't be written.");
        else if (Exists(std::filesystem::path(path) / L"Admin" / L"Startup.txt"))
            Show(dialog, IDC_MESSAGE, L"The launcher uses the server in this folder now.", Tone::kGood);
        else
            Say(dialog, L"No server in this folder yet: press Back, then Set up server.");
        ++app.hostChange;
        app.hostAt = 0;
        ShowAdvanced(dialog);
    }
    CoTaskMemFree(path);
    if (item)
        item->Release();
    open->Release();
}

void SetPorts(HWND dialog, bool usual) {
    const std::filesystem::path script = ServerScript(L"vu-server.ps1");
    if (script.empty() || app.gameSetting)
        return;
    if (app.hostBusy) {
        Fail(dialog, L"Stop the server first: its ports are set when it starts.");
        return;
    }
    const hostgame::Game usualGame;
    if (usual) {
        app.game.gamePort = usualGame.gamePort, app.game.vuPort = usualGame.vuPort, app.game.adminPort = usualGame.adminPort;
        ShowAdvanced(dialog);
    }
    std::wstring words = L"game ports";
    for (const int box : {IDC_A_GAMEPORT, IDC_A_VUPORT, IDC_A_ADMINPORT}) {
        const std::wstring port = WindowText(dialog, box);
        const int number = port.size() <= 5 ? _wtoi(port.c_str()) : 0;
        if (number < 1024 || number > 65535) {
            Fail(dialog, L"A port is a number from 1024 to 65535.");
            return;
        }
        words += L" " + std::to_wstring(number);
    }
    app.gameSetting = true;
    RunHidden(dialog, script, words);
    Say(dialog, L"Setting the ports...");
}

// This PC's own server's join link, its password in it: the caller wipes it. false: said why on the page.
bool OwnLink(HWND dialog, std::wstring& wide, bool& open) {
    const std::filesystem::path instance = InstancePath();
    std::string startup = ReadText(instance / L"Admin" / L"Startup.txt");
    std::string password = hosting::StartupValue(startup, "vars.gamePassword");
    Wipe(startup);
    std::string link, why;
    const bool made = hosting::InviteLink(ReadText(instance / L"server-guid.txt"), password, link, why);
    open = password.empty();
    Wipe(password);
    if (!made) {
        Fail(dialog, Widen("No invite link: " + why + "."));
        return false;
    }
    wide = Widen(link);
    Wipe(link);
    return true;
}

// The Host page's Join in VR: this PC's own server, no link to copy or paste.
void JoinOwn(HWND dialog) {
    if (Running(L"bf3.exe")) {
        Fail(dialog, L"Battlefield 3 is running: close it first (VU starts its own).");
        return;
    }
    std::wstring link;
    bool open = false;
    if (!OwnLink(dialog, link, open))
        return;
    std::wstring argument = L"-Link \"" + link + L"\"";
    SecureZeroMemory(link.data(), link.size() * sizeof(wchar_t));
    const bool started = RunScript(dialog, L"join.ps1", argument);
    SecureZeroMemory(argument.data(), argument.size() * sizeof(wchar_t));
    if (started)
        Show(dialog, IDC_MESSAGE, L"Joining your server. Put the headset on, pick your soldier and press DEPLOY.", Tone::kGood);
}

// The Host page's Set up server: the key picked once, then vu-server.ps1 easy does the rest (run again it does only what's missing).
void SetUpServer(HWND dialog) {
    const std::filesystem::path script = ServerScript(L"vu-server.ps1");
    if (script.empty() || app.gameSetting)
        return;
    if (!Exists(VuClient())) {
        Fail(dialog, L"Venice Unleashed isn't installed yet: the Setup page shows how.");
        return;
    }
    std::wstring words = L"easy";
    std::error_code error;
    const auto size = std::filesystem::file_size(InstancePath() / L"server.key", error);
    if (error || size == 0) {
        const int answer = MessageBoxW(dialog,
            L"Your server needs a key from Venice Unleashed. It's free.\n\nYes: I have it, let me pick the file (server.key).\nNo: open the page to make one. Then press this button again.\n\n"
            L"The bots (fun-bots) are downloaded from their own page on GitHub.",
            L"Set up server", MB_YESNOCANCEL | MB_ICONQUESTION);
        if (answer == IDNO)
            ShellExecuteW(dialog, L"open", L"https://veniceunleashed.net/keys", nullptr, nullptr, SW_SHOWNORMAL);
        if (answer != IDYES)
            return;
        IFileOpenDialog* open = nullptr;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&open))))
            return;
        const COMDLG_FILTERSPEC kinds[] = {{L"Server key", L"*.key"}, {L"All files", L"*.*"}};
        open->SetFileTypes(2, kinds);
        open->SetOptions(FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);
        open->SetTitle(L"Your server key (server.key)");
        IShellItem* downloads = nullptr;
        if (SUCCEEDED(SHGetKnownFolderItem(FOLDERID_Downloads, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(&downloads)))) {
            open->SetDefaultFolder(downloads);
            downloads->Release();
        }
        IShellItem* item = nullptr;
        PWSTR path = nullptr;
        if (SUCCEEDED(open->Show(dialog)) && SUCCEEDED(open->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
            words += L" -KeyPath \"" + std::wstring(path) + L"\"";
        CoTaskMemFree(path);
        if (item)
            item->Release();
        open->Release();
        if (words == L"easy")
            return;
    }
    app.gameSetting = app.settingUp = true;
    SetWindowTextW(GetDlgItem(dialog, IDC_H_START), L"Setting up...");
    EnableWindow(GetDlgItem(dialog, IDC_H_START), FALSE);
    RunHidden(dialog, script, words);
    Say(dialog, L"Setting up your server and fetching the bots. This takes up to a minute...");
}

void CopyInvite(HWND dialog) {
    std::wstring wide;
    bool open = false;
    if (!OwnLink(dialog, wide, open))
        return;
    bool copied = false;
    if (OpenClipboard(dialog)) {
        EmptyClipboard();
        if (HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (wide.size() + 1) * sizeof(wchar_t))) {
            memcpy(GlobalLock(memory), wide.c_str(), (wide.size() + 1) * sizeof(wchar_t));
            GlobalUnlock(memory);
            copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
            if (!copied)
                GlobalFree(memory);
        }
        CloseClipboard();
    }
    SecureZeroMemory(wide.data(), wide.size() * sizeof(wchar_t));
    if (copied)
        Show(dialog, IDC_MESSAGE, open ? L"Invite link copied. The server has no password: anyone with the link can join."
                                       : L"Invite link copied (not shown). It holds the server password: paste it to your friend privately, never in a public channel.",
             Tone::kGood);
    else
        Fail(dialog, L"The clipboard couldn't be opened: try again.");
}

// ---- The Settings page: bf3vr.ini's player settings (settingsfile.h), edited in place ----
// The list shows each setting's value: the file's, bf3vr.player.ini's where that one goes over it, or the mod's own default (muted) when the file
// hasn't the key; a change not saved yet in the accent. Save reads the file again and changes only the changed keys' lines, so a value the
// running game wrote meanwhile (F1's gun_flip, F11's pose_lag) stays.

struct SettingsRow {
    int entry;          // into settingsfile::Catalog(); -1 a group's heading
    const char* group;
};

struct SettingsPage {
    std::string text, player;  // bf3vr.ini and bf3vr.player.ini as last read
    bool found = false, playerFound = false;
    std::map<int, std::string> pending;  // entry -> its new value, not saved yet
    std::vector<SettingsRow> rows;
    bool filling = false;  // (the page setting its own controls: their notifications are its own)
    int lastRow = 1;       // the setting's row picked last (a heading passes the pick on away from it)
    bool toggleIsSwitch = false;  // the value button a switch (drawn with its knob) or a choice's (a plain button)
} settings;

std::filesystem::path PlayerIni() { return Beside(L"bf3vr.player.ini"); }
HWND SettingsList(HWND dialog) { return GetDlgItem(dialog, IDC_S_LIST); }

enum class Source { kFile, kPlayer, kDefault, kPending };

std::string SettingValue(int i, Source* source = nullptr) {
    const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(i)];
    Source from = Source::kDefault;
    std::string value = e.fallback;
    if (const auto p = settings.pending.find(i); p != settings.pending.end())
        value = p->second, from = Source::kPending;
    else if (e.playerFile && settingsfile::Get(settings.player, "stereo", e.key, value))
        from = Source::kPlayer;
    else if (settingsfile::Get(settings.text, e.section, e.key, value))
        from = Source::kFile;
    else
        value = e.fallback;
    if (source)
        *source = from;
    return value;
}

// What the value stands on without the change: the files' or the default.
std::string SavedValue(int i) {
    std::map<int, std::string> keep;
    keep.swap(settings.pending);
    const std::string value = SettingValue(i);
    keep.swap(settings.pending);
    return value;
}

// The server's own settings are the Host page's Game rules; the Settings page has the player's.
bool OnPage(const settingsfile::Entry& e) { return (std::string(e.section) == "host") == (app.current == kRules); }

int PickedSetting(HWND dialog) {
    const int r = ListView_GetNextItem(SettingsList(dialog), -1, LVNI_SELECTED);
    return r >= 0 && r < static_cast<int>(settings.rows.size()) ? settings.rows[static_cast<size_t>(r)].entry : -1;
}

void ShowSettingRow(HWND dialog, int r) {
    const SettingsRow& row = settings.rows[static_cast<size_t>(r)];
    std::wstring name, value;
    if (row.entry < 0) {
        name = Widen(row.group);
    } else {
        const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(row.entry)];
        name = Widen(e.label), value = Widen(settingsfile::Shown(e, SettingValue(row.entry)));
    }
    ListView_SetItemText(SettingsList(dialog), r, 0, name.data());
    ListView_SetItemText(SettingsList(dialog), r, 1, value.data());
}

void ShowSettingsButtons(HWND dialog) {
    const size_t changed = settings.pending.size();
    EnableWindow(GetDlgItem(dialog, IDC_S_SAVE), changed > 0);
    EnableWindow(GetDlgItem(dialog, IDC_S_UNDO), changed > 0);
}

// The right side for the picked setting: its name, its key, what it does, its value in the control its kind takes, where the value comes from.
void ShowPicked(HWND dialog) {
    const int i = PickedSetting(dialog);
    const bool settingsShown = app.current == kSettings || app.current == kRules;
    const auto show = [&](int control, bool on) { ShowWindow(GetDlgItem(dialog, control), settingsShown && on ? SW_SHOWNA : SW_HIDE); };
    if (i < 0) {
        for (int control : {IDC_S_VALUE, IDC_S_DOWN, IDC_S_UP, IDC_S_TOGGLE, IDC_S_DEFAULT, IDC_S_VALUE_LABEL})
            show(control, false);
        SetDlgItemTextW(dialog, IDC_S_NAME, L"");
        SetDlgItemTextW(dialog, IDC_S_KEY, L"");
        Show(dialog, IDC_S_NOTE, settings.found ? L"Pick a setting in the list." : L"bf3vr.ini isn't beside the launcher: the list shows the mod's defaults.",
             settings.found ? Tone::kNormal : Tone::kBad);
        SetDlgItemTextW(dialog, IDC_S_STATE, L"");
        ShowSettingsButtons(dialog);
        return;
    }
    const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(i)];
    Source source = Source::kDefault;
    const std::string value = SettingValue(i, &source);
    const bool typed = e.kind == settingsfile::Kind::kNumber || e.kind == settingsfile::Kind::kText;
    show(IDC_S_VALUE_LABEL, true);
    show(IDC_S_VALUE, typed);
    {
        // (An address takes the whole width; a number leaves room for its - and +.)
        const RECT box = ToPixels(dialog, RECT{264, 136, e.kind == settingsfile::Kind::kText ? 404 : 356, 149});
        SetWindowPos(GetDlgItem(dialog, IDC_S_VALUE), nullptr, box.left, box.top, box.right - box.left, box.bottom - box.top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    show(IDC_S_DOWN, e.kind == settingsfile::Kind::kNumber);
    show(IDC_S_UP, e.kind == settingsfile::Kind::kNumber);
    show(IDC_S_TOGGLE, !typed);
    show(IDC_S_DEFAULT, true);
    SetDlgItemTextW(dialog, IDC_S_NAME, Widen(e.label).c_str());
    std::string key = std::string("[") + e.section + "] " + e.key;
    if (e.kind == settingsfile::Kind::kNumber) {
        key += "  \xc2\xb7  " + settingsfile::Number(e.low) + " to " + settingsfile::Number(e.high) + (!*e.unit ? std::string() : std::string(e.unit) == "\xc2\xb0" ? std::string(e.unit) : std::string(" ") + e.unit);
        if (e.zeroOff)
            key += ", or 0";
    }
    SetDlgItemTextW(dialog, IDC_S_KEY, Widen(key).c_str());
    Show(dialog, IDC_S_NOTE, Widen(e.note), Tone::kNormal);
    settings.filling = true;
    if (typed) {
        // (A text box shows the number as the file holds it; the list shows it with its unit.)
        if (GetFocus() != GetDlgItem(dialog, IDC_S_VALUE))  // (never under the player's typing: the caret stays)
            SetDlgItemTextW(dialog, IDC_S_VALUE, Widen(value).c_str());
        SendDlgItemMessageW(dialog, IDC_S_VALUE, EM_SETCUEBANNER, TRUE,
                            reinterpret_cast<LPARAM>(e.kind == settingsfile::Kind::kText ? L"http://<host>:47300" : L""));
    } else {
        const HWND toggle = GetDlgItem(dialog, IDC_S_TOGGLE);
        settings.toggleIsSwitch = e.kind == settingsfile::Kind::kSwitch;
        const std::wstring shown = Widen(settingsfile::Shown(e, value));
        SetWindowTextW(toggle, e.kind == settingsfile::Kind::kSwitch ? shown.c_str() : (shown + L"   (click for the next)").c_str());
        theme::set_checked(toggle, e.kind == settingsfile::Kind::kSwitch && shown == L"On");
        InvalidateRect(toggle, nullptr, TRUE);
    }
    settings.filling = false;
    const bool isDefault = SettingValue(i) == e.fallback;
    EnableWindow(GetDlgItem(dialog, IDC_S_DEFAULT), !isDefault);
    std::wstring state;
    Tone tone = Tone::kNormal;
    switch (source) {
    case Source::kPending:
        state = L"Changed, not saved yet (was " + Widen(settingsfile::Shown(e, SavedValue(i))) + L").", tone = Tone::kGood;
        break;
    case Source::kPlayer: state = L"From bf3vr.player.ini, your own view as Page Up / Page Down left it: it goes over bf3vr.ini, and Save writes both."; break;
    case Source::kFile: state = isDefault ? L"In bf3vr.ini, at the mod's default." : L"In bf3vr.ini."; break;
    case Source::kDefault: state = L"Not in bf3vr.ini: the mod's default. Save adds the line."; break;
    }
    Show(dialog, IDC_S_STATE, state, tone);
    ShowSettingsButtons(dialog);
}

// The value given for the picked setting: kept as a change (or the change dropped, back at the saved value), the list and the right side again.
void SetPicked(HWND dialog, const std::string& value) {
    const int i = PickedSetting(dialog);
    if (i < 0)
        return;
    if (value == SavedValue(i))
        settings.pending.erase(i);
    else
        settings.pending[i] = value;
    for (size_t r = 0; r < settings.rows.size(); ++r)
        if (settings.rows[r].entry == i)
            ShowSettingRow(dialog, static_cast<int>(r));
    ShowPicked(dialog);
    const size_t n = settings.pending.size();
    if (n)
        Say(dialog, std::to_wstring(n) + (n == 1 ? L" change" : L" changes") + L" not saved yet: Save writes them into bf3vr.ini.");
}

void TypedSetting(HWND dialog) {
    const int i = PickedSetting(dialog);
    if (i < 0 || settings.filling)
        return;
    const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(i)];
    std::string value, why;
    if (!settingsfile::Normalize(e, Narrow(WindowText(dialog, IDC_S_VALUE)), value, why)) {
        Fail(dialog, Widen(std::string(e.label) + ": " + why + "."));
        return;
    }
    // (The box keeps what was typed, "2.50" say, while it has the focus; the list and the file get the value as the file writes it.)
    if (value == SavedValue(i))
        settings.pending.erase(i);
    else
        settings.pending[i] = value;
    for (size_t r = 0; r < settings.rows.size(); ++r)
        if (settings.rows[r].entry == i)
            ShowSettingRow(dialog, static_cast<int>(r));
    ShowPicked(dialog);
    const size_t n = settings.pending.size();
    Say(dialog, n ? std::to_wstring(n) + (n == 1 ? L" change" : L" changes") + L" not saved yet: Save writes them into bf3vr.ini." : L"No changes.");
}

void StepSetting(HWND dialog, int direction) {
    const int i = PickedSetting(dialog);
    if (i >= 0)
        SetPicked(dialog, settingsfile::Step(settingsfile::Catalog()[static_cast<size_t>(i)], SettingValue(i), direction));
}

void LoadSettings(HWND dialog) {
    settings.found = Exists(Ini());
    settings.text = settings.found ? ReadText(Ini()) : std::string();
    settings.playerFound = Exists(PlayerIni());
    settings.player = settings.playerFound ? ReadText(PlayerIni()) : std::string();
    const HWND list = SettingsList(dialog);
    const int picked = PickedSetting(dialog);
    settings.filling = true;
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(list);
    settings.rows.clear();
    const auto& catalog = settingsfile::Catalog();
    for (size_t i = 0; i < catalog.size(); ++i) {
        if (!OnPage(catalog[i]))
            continue;
        if (settings.rows.empty() || std::string(catalog[i].group) != settings.rows.back().group)
            settings.rows.push_back({-1, catalog[i].group});
        settings.rows.push_back({static_cast<int>(i), catalog[i].group});
    }
    int select = 1;
    for (size_t r = 0; r < settings.rows.size(); ++r) {
        LVITEMW item{};
        item.mask = LVIF_TEXT, item.iItem = static_cast<int>(r), item.pszText = const_cast<wchar_t*>(L"");
        ListView_InsertItem(list, &item);
        ShowSettingRow(dialog, static_cast<int>(r));
        if (settings.rows[r].entry == picked && picked >= 0)
            select = static_cast<int>(r);
    }
    ListView_SetItemState(list, select, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_EnsureVisible(list, select, FALSE);
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(list, nullptr, TRUE);
    settings.filling = false;
    ShowPicked(dialog);
}

bool WriteWhole(const std::filesystem::path& path, const std::string& text) {
    const std::filesystem::path temporary = path.wstring() + L".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file.write(text.data(), static_cast<std::streamsize>(text.size()));
        if (!file)
            return false;
    }
    return MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
}

void SaveSettings(HWND dialog) {
    if (settings.pending.empty())
        return;
    if (!Exists(Ini())) {
        Fail(dialog, L"bf3vr.ini isn't beside the launcher (the package ships it): unpack the package again, then change the settings here.");
        return;
    }
    // (Read again now: the game may have written a key of its own since the page last read it.)
    std::string text = ReadText(Ini()), player = Exists(PlayerIni()) ? ReadText(PlayerIni()) : std::string();
    const std::string playerBefore = player;
    bool directoryChanged = false, rules = false, own = false;
    for (const auto& [i, value] : settings.pending) {
        const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(i)];
        text = settingsfile::Set(text, e.section, e.key, value);
        std::string held;
        if (e.playerFile && settingsfile::Get(player, "stereo", e.key, held))
            player = settingsfile::Set(player, "stereo", e.key, value);
        directoryChanged = directoryChanged || std::string(e.key) == "directory";
        (std::string(e.section) == "host" ? rules : own) = true;
    }
    if (!WriteWhole(Ini(), text) || (player != playerBefore && !WriteWhole(PlayerIni(), player))) {
        Fail(dialog, L"bf3vr.ini beside the launcher couldn't be written (is the folder read-only?). Nothing is lost: Save again.");
        return;
    }
    const size_t n = settings.pending.size();
    settings.pending.clear();
    LoadSettings(dialog);
    std::wstring said = L"Saved " + std::to_wstring(n) + (n == 1 ? L" change" : L" changes") + L" into bf3vr.ini" +
                        (player != playerBefore ? L" and bf3vr.player.ini." : L".");
    if (rules)
        said += L" Your server gets its rules while it runs and the Host tab is open.", app.hostAt = 0;
    if (own)
        said += Running(L"bf3.exe") || Running(L"vu.exe") ? L" The game reads them at its next start (F8, F1, F11 and Home change theirs live)."
                                                          : L" The game reads them when it starts.";
    Show(dialog, IDC_MESSAGE, said, Tone::kGood);
    if (directoryChanged) {
        app.directory = ReadDirectoryAddress();
        app.servers.clear();
        app.directorySaid.clear();
        app.directoryOk = true, app.fetchedAt = 0;
        StartFetch(dialog);
        FillList(dialog);
    }
}

void UndoSettings(HWND dialog) {
    settings.pending.clear();
    LoadSettings(dialog);
    Say(dialog, L"Changes undone: the list shows bf3vr.ini as it is.");
}

void InitSettingsList(HWND dialog) {
    const HWND list = SettingsList(dialog);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SetWindowTheme(list, L"DarkMode_Explorer", nullptr);
    ListView_SetBkColor(list, theme::color::surface);
    ListView_SetTextBkColor(list, theme::color::surface);
    ListView_SetTextColor(list, theme::color::text);
    for (int c = 0; c < 2; ++c) {
        LVCOLUMNW column{};
        column.mask = LVCF_WIDTH | LVCF_SUBITEM;
        column.cx = 100, column.iSubItem = c;
        ListView_InsertColumn(list, c, &column);
    }
    if (HIMAGELIST rows = ImageList_Create(1, theme::scale(20), ILC_COLOR32, 0, 0))
        ListView_SetImageList(list, rows, LVSIL_SMALL);
}

void SizeSettingsColumns(HWND dialog) {
    const HWND list = SettingsList(dialog);
    RECT area{};
    GetClientRect(list, &area);
    const int width = area.right - area.left - GetSystemMetrics(SM_CXVSCROLL);
    ListView_SetColumnWidth(list, 0, width * 56 / 100);
    ListView_SetColumnWidth(list, 1, width - width * 56 / 100);
}

// A heading row in the page's small capitals on the chrome; a setting's row as the server table's, its value muted at the default, in the
// accent when changed and not saved.
LRESULT DrawSettingsRows(NMLVCUSTOMDRAW& draw) {
    switch (draw.nmcd.dwDrawStage) {
    case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
    case CDDS_ITEMPREPAINT: {
        const HWND list = draw.nmcd.hdr.hwndFrom;
        const int r = static_cast<int>(draw.nmcd.dwItemSpec);
        if (r < 0 || r >= static_cast<int>(settings.rows.size()))
            return CDRF_DODEFAULT;
        const SettingsRow& row = settings.rows[static_cast<size_t>(r)];
        RECT whole{};
        ListView_GetItemRect(list, r, &whole, LVIR_BOUNDS);
        const HDC dc = draw.nmcd.hdc;
        SetBkMode(dc, TRANSPARENT);
        if (row.entry < 0) {
            FillRect(dc, &whole, theme::brush(theme::surface::chrome));
            RECT words = whole;
            InflateRect(&words, -theme::scale(6), 0);
            const HGDIOBJ old = SelectObject(dc, theme::get(theme::font::label));
            SetTextColor(dc, theme::color::accent);
            const std::wstring name = Widen(row.group);
            DrawTextW(dc, name.c_str(), -1, &words, DT_LEFT | DT_BOTTOM | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(dc, old);
            return CDRF_SKIPDEFAULT;
        }
        const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(row.entry)];
        Source source = Source::kDefault;
        const std::string value = SettingValue(row.entry, &source);
        const bool selected = ListView_GetItemState(list, r, LVIS_SELECTED) != 0;
        const bool hot = (draw.nmcd.uItemState & CDIS_HOT) != 0;
        SetDCBrushColor(dc, selected ? theme::color::accent : hot ? theme::color::raised : theme::color::surface);
        FillRect(dc, &whole, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        const HGDIOBJ old = SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0)));
        for (int c = 0; c < 2; ++c) {
            RECT cell{};
            ListView_GetSubItemRect(list, r, c, LVIR_BOUNDS, &cell);
            if (c == 0)
                cell.right = cell.left + ListView_GetColumnWidth(list, 0);
            InflateRect(&cell, -theme::scale(c == 0 ? 10 : 6), 0);
            std::wstring text = c == 0 ? Widen(e.label) : Widen(settingsfile::Shown(e, value));
            if (c == 1 && source == Source::kPending)
                text = std::wstring(1, 0x2022) + L" " + text;
            SetTextColor(dc, selected                                   ? theme::color::on_accent
                             : c == 1 && source == Source::kPending      ? theme::color::accent
                             : c == 1 && value == e.fallback             ? theme::color::muted
                                                                         : theme::color::text);
            DrawTextW(dc, text.c_str(), -1, &cell, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        SelectObject(dc, old);
        return CDRF_SKIPDEFAULT;
    }
    case CDDS_POSTPAINT: {
        const HWND list = draw.nmcd.hdr.hwndFrom;
        RECT below{};
        GetClientRect(list, &below);
        const int count = ListView_GetItemCount(list);
        if (count > 0) {
            RECT last{};
            ListView_GetItemRect(list, count - 1, &last, LVIR_BOUNDS);
            below.top = std::max(below.top, last.bottom);
        }
        if (below.bottom > below.top) {
            SetDCBrushColor(draw.nmcd.hdc, theme::color::surface);
            FillRect(draw.nmcd.hdc, &below, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        }
        return CDRF_DODEFAULT;
    }
    default: return CDRF_DODEFAULT;
    }
}

// ---- Weapons (#107): every gun and how it reloads, from the mod's own table (src/gunstatus.h, docs/WEAPONS.md's) ----

struct WeaponRow {
    int gun;  // gunstatus::kGuns' row, -1 for a class's heading
    std::string text;
};
std::vector<WeaponRow> weaponRows;

LRESULT DrawWeaponRows(NMLVCUSTOMDRAW& draw) {
    const HWND list = draw.nmcd.hdr.hwndFrom;
    const HDC dc = draw.nmcd.hdc;
    if (draw.nmcd.dwDrawStage == CDDS_PREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    const int r = static_cast<int>(draw.nmcd.dwItemSpec);
    if (draw.nmcd.dwDrawStage != CDDS_ITEMPREPAINT || r < 0 || r >= static_cast<int>(weaponRows.size()))
        return CDRF_DODEFAULT;
    const WeaponRow& row = weaponRows[static_cast<size_t>(r)];
    RECT whole{};
    ListView_GetItemRect(list, r, &whole, LVIR_BOUNDS);
    SetBkMode(dc, TRANSPARENT);
    const bool heading = row.gun < 0, selected = !heading && ListView_GetItemState(list, r, LVIS_SELECTED) != 0;
    SetDCBrushColor(dc, selected ? theme::color::accent : theme::color::surface);
    FillRect(dc, &whole, heading ? theme::brush(theme::surface::chrome) : static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    const HGDIOBJ old = SelectObject(dc, heading ? theme::get(theme::font::label) : reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0)));
    RECT cell = whole;
    InflateRect(&cell, -theme::scale(heading ? 6 : 10), 0);
    SetTextColor(dc, heading ? theme::color::accent : selected ? theme::color::on_accent : theme::color::text);
    DrawTextW(dc, Widen(row.text).c_str(), -1, &cell, DT_LEFT | (heading ? DT_BOTTOM : DT_VCENTER) | DT_SINGLELINE | DT_NOPREFIX);
    if (!heading) {
        cell.left = whole.left + (whole.right - whole.left) * 45 / 100;
        if (!selected)
            SetTextColor(dc, theme::color::muted);
        DrawTextW(dc, Widen(gunstatus::ReloadWords(gunstatus::kGuns[row.gun].reload)).c_str(), -1, &cell, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    SelectObject(dc, old);
    return CDRF_SKIPDEFAULT;
}

void InitWeapons(HWND dialog) {
    const HWND list = GetDlgItem(dialog, IDC_W_LIST);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SetWindowTheme(list, L"DarkMode_Explorer", nullptr);
    ListView_SetBkColor(list, theme::color::surface);
    ListView_SetTextBkColor(list, theme::color::surface);
    if (HIMAGELIST rows = ImageList_Create(1, theme::scale(20), ILC_COLOR32, 0, 0))
        ListView_SetImageList(list, rows, LVSIL_SMALL);
    RECT area{};
    GetClientRect(list, &area);
    LVCOLUMNW column{};
    column.mask = LVCF_WIDTH, column.cx = area.right - area.left - GetSystemMetrics(SM_CXVSCROLL);
    ListView_InsertColumn(list, 0, &column);
    // Under each class's heading, the classes in the order the table first has them.
    const int guns = static_cast<int>(std::size(gunstatus::kGuns));
    int byHand = 0;
    std::vector<std::string> classes;
    for (const gunstatus::Gun& g : gunstatus::kGuns) {
        byHand += g.reload == gunstatus::Reload::kByHand || g.reload == gunstatus::Reload::kBelt;
        if (std::find(classes.begin(), classes.end(), g.kind) == classes.end())
            classes.push_back(g.kind);
    }
    weaponRows.clear();
    for (const std::string& kind : classes) {
        weaponRows.push_back({-1, kind});
        for (int g = 0; g < guns; ++g)
            if (kind == gunstatus::kGuns[g].kind)
                weaponRows.push_back({g, gunstatus::kGuns[g].name});
    }
    for (size_t r = 0; r < weaponRows.size(); ++r) {
        std::wstring name = Widen(weaponRows[r].text);
        LVITEMW item{};
        item.mask = LVIF_TEXT, item.iItem = static_cast<int>(r), item.pszText = name.data();
        ListView_InsertItem(list, &item);
    }
    SetDlgItemTextW(dialog, IDC_W_COUNT, (std::to_wstring(byHand) + L" of " + std::to_wstring(guns) + L" guns reload by hand on our servers.").c_str());
    SetDlgItemTextW(dialog, IDC_W_HOW, L"1. Tap B: the magazine drops, on a gun with a magazine button. On the others pull it out with your free hand.\r\n"
                                       L"2. Take a fresh one at your belly and push it in.\r\n"
                                       L"3. If the gun was empty, draw its handle or slide.\r\n\r\n"
                                       L"Hold B on any gun for the game's own reload.");
}

// A heading picked (by a click or the arrow keys) passes the pick on to the setting below it, or above it going up.
void SettingPicked(HWND dialog, const NMLISTVIEW& change) {
    if (settings.filling || !(change.uNewState & LVIS_SELECTED) || change.iItem < 0 || change.iItem >= static_cast<int>(settings.rows.size()))
        return;
    if (settings.rows[static_cast<size_t>(change.iItem)].entry < 0) {
        const int next = change.iItem + (settings.lastRow > change.iItem && change.iItem > 0 ? -1 : 1);
        if (next >= 0 && next < static_cast<int>(settings.rows.size())) {
            ListView_SetItemState(SettingsList(dialog), next, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(SettingsList(dialog), next, FALSE);
        }
        return;
    }
    settings.lastRow = change.iItem;
    ShowPicked(dialog);
}

// --change and --save (the bench's look at the page without a click, as --shot): each change picked in the list and given as typed, then Save.
void BenchChanges(HWND dialog) {
    for (const auto& [section, key, value] : app.changes) {
        int row = -1;
        for (size_t r = 0; r < settings.rows.size(); ++r) {
            const int i = settings.rows[r].entry;
            if (i >= 0 && Widen(settingsfile::Catalog()[static_cast<size_t>(i)].section) == section && Widen(settingsfile::Catalog()[static_cast<size_t>(i)].key) == key)
                row = static_cast<int>(r);
        }
        if (row < 0) {
            Fail(dialog, L"--change: no setting [" + section + L"] " + key + L" on the page.");
            return;
        }
        ListView_SetItemState(SettingsList(dialog), row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(SettingsList(dialog), row, FALSE);
        const settingsfile::Entry& e = settingsfile::Catalog()[static_cast<size_t>(settings.rows[static_cast<size_t>(row)].entry)];
        std::string normal, why;
        if (!settingsfile::Normalize(e, Narrow(value), normal, why)) {
            Fail(dialog, Widen(std::string(e.label) + ": " + why + "."));
            return;
        }
        SetPicked(dialog, normal);
    }
    if (app.save)
        SaveSettings(dialog);
}

// ---- The Setup page: what this PC still needs (ready.h), and the updates (update.h) ----

std::filesystem::path KnownFolder(const KNOWNFOLDERID& id) {
    PWSTR text = nullptr;
    std::filesystem::path path;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &text)))
        path = text;
    CoTaskMemFree(text);
    return path;
}
std::filesystem::path VuClient() { return KnownFolder(FOLDERID_LocalAppData) / L"VeniceUnleashed" / L"client" / L"vu.exe"; }

ready::Facts LookAtPc() {
    ready::Facts f;
    wchar_t folder[MAX_PATH]{};
    DWORD size = sizeof(folder);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\EA Games\\Battlefield 3", L"Install Dir", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY, nullptr, folder, &size) ==
        ERROR_SUCCESS)
        f.game = folder[0] && Exists(std::filesystem::path(folder) / L"bf3.exe");
    f.started = Exists(KnownFolder(FOLDERID_Documents) / L"Battlefield 3" / L"settings" / L"PROF_SAVE_profile");
    f.vu = Exists(VuClient());
    const std::filesystem::path licences = KnownFolder(FOLDERID_ProgramData) / L"Electronic Arts" / L"EA Services" / L"License";
    for (const wchar_t* name : ready::kLicences)
        f.activated = f.activated || Exists(licences / name);
    DWORD installed = 0;
    size = sizeof(installed);
    f.steamVr = (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\Apps\\250820", L"Installed", RRF_RT_REG_DWORD, nullptr, &installed, &size) ==
                     ERROR_SUCCESS && installed) || Running(L"vrserver.exe");
    f.injector = Exists(Beside(L"injector.exe"));
    f.files = !ServerScript(L"vu-server.ps1").empty();
    for (const wchar_t* name : {L"bf3vr.dll", L"bf3vr.ini", L"join.ps1", L"gamesounds.exe"})
        f.files = f.files && Exists(Beside(name));
    return f;
}

void ShowReady(HWND dialog) {
    const ready::Facts facts = LookAtPc();
    for (int i = 0; i < ready::kItemCount; ++i) {
        const ready::Row row = ready::Look(static_cast<ready::Item>(i), facts);
        const std::wstring says = Widen(row.says), button = Widen(row.button);
        // (Every 2 s: only what changed is drawn again, or the page flickers.)
        if (WindowText(dialog, IDC_R_SAYS + i) != says)
            Show(dialog, IDC_R_SAYS + i, says, row.ok ? Tone::kGood : Tone::kBad);
        const HWND fix = GetDlgItem(dialog, IDC_R_FIX + i);
        if (WindowText(dialog, IDC_R_FIX + i) != button)
            SetWindowTextW(fix, button.c_str());
        ShowWindow(fix, app.current == kReady && !button.empty() ? SW_SHOWNA : SW_HIDE);
    }
    const int missing = ready::Missing(facts);
    const std::wstring hint = missing == 0 ? L"You're ready. Solo is against bots, on a server of your own."
                              : missing == 1 ? L"One thing left to do. Then pick one of these."
                                             : std::to_wstring(missing) + L" things left to do. Then pick one of these.";
    if (WindowText(dialog, IDC_R_HINT) != hint)
        SetDlgItemTextW(dialog, IDC_R_HINT, hint.c_str()), InvalidateRect(GetDlgItem(dialog, IDC_R_HINT), nullptr, TRUE);
    for (const int id : {IDC_R_BOTS, IDC_R_FRIEND})
        EnableWindow(GetDlgItem(dialog, id), missing == 0);
    EnableWindow(GetDlgItem(dialog, IDC_R_UPDATE), !app.updating);
}

void Browse(HWND dialog, const wchar_t* address) {
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(dialog, L"open", address, nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
        Fail(dialog, std::wstring(L"Windows couldn't open ") + address);
}

void Fix(HWND dialog, ready::Item item) {
    const ready::Facts facts = LookAtPc();
    switch (item) {
    case ready::kGame: Browse(dialog, L"https://store.steampowered.com/app/1238820"); break;
    case ready::kVu:
        if (facts.vu)
            OpenPath(dialog, VuClient(), false);
        else
            Browse(dialog, L"https://docs.veniceunleashed.net/general/playing/");
        break;
    case ready::kActivated:
        if (!Running(L"EADesktop.exe")) {
            Fail(dialog, L"Open the EA app and sign in first, then press Activate again.");
            break;
        }
        // (The same words as the Start menu's Activate BF3, which VU's installer makes.)
        if (reinterpret_cast<INT_PTR>(ShellExecuteW(dialog, L"open", VuClient().c_str(), L"-console -wait -activate -lsx", VuClient().parent_path().c_str(), SW_SHOWNORMAL)) <= 32)
            Fail(dialog, L"Venice Unleashed didn't start.");
        else
            Say(dialog, L"Venice Unleashed's own window says how it went.");
        break;
    case ready::kSteamVr:
        Browse(dialog, Running(L"steam.exe") ? L"steam://install/250820" : L"https://store.steampowered.com/app/250820");
        break;
    case ready::kMod:
        if (!facts.files) {
            Browse(dialog, Widen(update::kPage).c_str());
            break;
        }
        // (Windows Security's own page: the player decides and adds the folder, nothing is changed from here.)
        Browse(dialog, L"windowsdefender://threatsettings");
        Say(dialog, L"Under Exclusions add only this folder: " + app.dir.wstring() + L". Then install BF3 VR again. Leave your antivirus on.");
        break;
    default: break;
    }
}

struct UpdateSaid {
    update::Release release;
    std::string why;              // not empty: it failed
    std::filesystem::path setup;  // the installer fetched and checked
};

template <typename Work>
void UpdateWork(HWND dialog, Work work) {
    app.updating = true;
    EnableWindow(GetDlgItem(dialog, IDC_R_UPDATE), FALSE);
    std::thread([dialog, work] {
        auto* said = new UpdateSaid;
        work(*said);
        if (!PostMessageW(dialog, kUpdateMessage, 0, reinterpret_cast<LPARAM>(said)))
            delete said;
    }).detach();
}

void CheckForUpdates(HWND dialog) {
    if (app.updating)
        return;
    Say(dialog, L"Asking GitHub for the newest version...");
    UpdateWork(dialog, [](UpdateSaid& said) {
        std::string body;
        if (update::Get(update::kFeed, 8u << 20, body, said.why) && !update::Newest(body, said.release))
            said.why = "GitHub's answer wasn't a list of releases";
    });
}

void UpdateAnswered(HWND dialog, const UpdateSaid& said) {
    app.updating = false;
    if (!said.why.empty()) {
        Fail(dialog, Widen("No update: " + said.why + "."));
        return;
    }
    if (!said.setup.empty()) {
        // Over this copy (/DIR), the player's own files kept (tools/installer/bf3vr.iss); it opens the launcher again.
        const std::wstring words = L"/SILENT /NORESTART /REOPEN=1 /DIR=\"" + app.dir.wstring() + L"\"";
        if (reinterpret_cast<INT_PTR>(ShellExecuteW(dialog, L"open", said.setup.c_str(), words.c_str(), nullptr, SW_SHOWNORMAL)) <= 32)
            Fail(dialog, L"The installer didn't start.");
        else
            SendMessageW(dialog, WM_COMMAND, IDCANCEL, 0);
        return;
    }
    if (said.release.tag.empty() || update::Compare(said.release.tag, BF3VR_VERSION_TEXT) <= 0) {
        Show(dialog, IDC_MESSAGE, L"You have the newest version.", Tone::kGood);
        return;
    }
    const std::wstring tag = Widen(said.release.tag);
    if (said.release.url.empty() || said.release.sha256.empty() || !Exists(Beside(L"join.ps1"))) {
        Say(dialog, tag + L" is out: get it from the page that opens.");
        Browse(dialog, Widen(update::kPage).c_str());
        return;
    }
    if (MessageBoxW(dialog, (tag + L" is out. You have " + Widen(BF3VR_VERSION_TEXT) + L".\n\nDownload and install it now? The launcher closes and opens again. Your settings stay.").c_str(),
                    L"BF3 VR launcher", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    if (Running(L"vu.exe") || Running(L"vu.com") || Running(L"bf3.exe") || Running(L"injector.exe")) {
        Fail(dialog, L"Close the game and its injector window and stop your server first, then check again.");
        return;
    }
    Say(dialog, L"Downloading " + tag + L"...");
    UpdateWork(dialog, [release = said.release](UpdateSaid& next) {
        std::string body;
        if (!update::Get(release.url, 128u << 20, body, next.why))
            return;
        if (update::Sha256(body) != release.sha256) {
            next.why = "the download isn't the file GitHub lists (its SHA-256 differs)";
            return;
        }
        std::error_code error;
        const std::filesystem::path folder = std::filesystem::temp_directory_path(error) / L"bf3vr-update", file = folder / Widen(update::kInstaller);
        std::filesystem::create_directories(folder, error);
        std::ofstream out(file, std::ios::binary);
        out.write(body.data(), static_cast<std::streamsize>(body.size()));
        out.close();
        if (out)
            next.setup = file;
        else
            next.why = "the download couldn't be saved";
    });
}

// ---- The Campaign page and the status ----

constexpr wchar_t kOriginal[] = L"https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer";

// The campaign isn't played from here for now (the owner, 2027-01-01): its greyed tab names the original mod. The page stays behind --page campaign.
void OfferOriginal(HWND dialog) {
    if (MessageBoxW(dialog, (std::wstring(L"This launcher is for multiplayer.\n\nThe campaign in VR is the original mod, BF3 VR: The Great Destroyer by criminalvictory:\n") + kOriginal +
                             L"\n\nOpen its page?").c_str(),
                    L"BF3 VR launcher", MB_YESNO | MB_ICONINFORMATION) == IDYES)
        Browse(dialog, kOriginal);
}

std::wstring ReadyWords(int missing) {
    return missing == 0 ? L"Setup: everything is there" : L"Setup: " + std::to_wstring(missing) + (missing == 1 ? L" thing" : L" things") + L" missing";
}

// The header's Setup icon: a checkmark or an X, and its words when pointed at (and for a screen reader: the button's own text).
void ShowReadyIcon(HWND dialog) {
    const int missing = ready::Missing(LookAtPc());
    const HWND icon = GetDlgItem(dialog, IDC_TAB_READY);
    std::wstring words = ReadyWords(missing);
    TTTOOLINFOW tip{sizeof(tip)};
    tip.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    tip.hwnd = dialog, tip.uId = reinterpret_cast<UINT_PTR>(icon), tip.lpszText = words.data();
    if (!app.readyTip) {
        app.readyTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                       CW_USEDEFAULT, dialog, nullptr, GetModuleHandleW(nullptr), nullptr);
        SendMessageW(app.readyTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tip));
    } else if (WindowText(dialog, IDC_TAB_READY) == words) {
        return;  // (every 2 s: only a change is drawn)
    }
    SendMessageW(app.readyTip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tip));
    app.ready = missing == 0;
    SetWindowTextW(icon, words.c_str());
    InvalidateRect(icon, nullptr, TRUE);
}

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
    UpdateButtons(dialog);
    ShowReadyIcon(dialog);
    if (app.current == kReady)
        ShowReady(dialog);
    if (app.current == kTogether) {
        if (!app.fetching && (app.fetchedAt == 0 || GetTickCount64() - app.fetchedAt > kStaleAfter))
            StartFetch(dialog);
        ShowStatus(dialog);
    }
    if ((app.current == kHost || app.current == kAdvanced || app.current == kRules) && !app.hostLooking && (app.hostAt == 0 || GetTickCount64() - app.hostAt > kHostEvery))
        StartHostLook(dialog);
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

// ---- The window (BF4-VR's launcher's, ported) ----

void ShowPage(HWND dialog, Page shown) {
    app.current = shown;
    ForEachChild(dialog, [&](HWND child, int control) {
        const int owner = PageOf(control);
        // (Game rules is the Settings page's list and editor, but for the three buttons under the list.)
        const bool lent = shown == kRules && owner == kSettings && control != IDC_S_INI && control != IDC_S_FOLDER && control != IDC_S_REPORT;
        if (owner >= 0)
            ShowWindow(child, owner == shown || lent ? SW_SHOWNA : SW_HIDE);
    });
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_READY), shown == kReady);
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_CAMPAIGN), shown == kCampaign);
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_TOGETHER), shown == kTogether);
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_SETTINGS), shown == kSettings);
    theme::set_checked(GetDlgItem(dialog, IDC_TAB_HOST), shown == kHost || shown == kAdvanced || shown == kRules);
    SendMessageW(dialog, DM_SETDEFID, shown == kCampaign ? IDC_C_START : shown == kTogether ? IDC_T_JOIN : shown == kHost ? IDC_H_START : shown == kAdvanced ? IDC_A_BACK : shown == kReady ? IDC_R_BOTS : IDC_S_SAVE, 0);
    if (shown == kReady)
        ShowReady(dialog);
    if (shown == kHost)
        StartHostLook(dialog);
    if (shown == kAdvanced)
        ShowAdvanced(dialog);
    if (shown == kSettings || shown == kRules)
        LoadSettings(dialog);  // (only the picked setting's own value control stays shown)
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
    case IDC_TAB_READY: return app.ready ? theme::button::tab_done : theme::button::tab_todo;
    case IDC_TAB_CAMPAIGN: return theme::button::tab_off;
    case IDC_TAB_TOGETHER:
    case IDC_TAB_SETTINGS:
    case IDC_TAB_HOST: return theme::button::tab;
    case IDC_MINIMIZE: return theme::button::minimize;
    case IDCANCEL: return theme::button::close;
    case IDC_C_START:
    case IDC_T_JOIN:
    case IDC_R_BOTS:
    case IDC_R_FRIEND:
    case IDC_H_START: return theme::button::launch;
    case IDC_H_PASSON:
    case IDC_T_VRONLY: return theme::button::toggle;
    case IDC_S_TOGGLE: return settings.toggleIsSwitch ? theme::button::toggle : theme::button::normal;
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
    // The owner's wallpaper behind every page, dimmed (theme::draw_wallpaper), between the header and the footer.
    const RECT page{0, ToPixels(dialog, kHeaderBand).bottom, client.right, footer.top};
    const bool wallpaper = theme::draw_wallpaper(dc, page);
    if (app.current == kCampaign)
        theme::draw_art(dc, ToPixels(dialog, kArt), page);
    for (const RECT& panel : kPanels[app.current])
        if (panel.right > panel.left)
            theme::draw_panel(dc, ToPixels(dialog, panel));
    BitBlt(target, 0, 0, client.right, client.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteDC(dc);
    // Kept as the controls' backdrop (WM_CTLCOLORSTATIC, theme::draw_button): over the wallpaper a solid caption box would hide it.
    if (app.backdropBrush)
        DeleteObject(app.backdropBrush);
    if (app.backdrop)
        DeleteObject(app.backdrop);
    app.backdrop = wallpaper ? bitmap : nullptr;
    app.backdropBrush = wallpaper ? CreatePatternBrush(bitmap) : nullptr;
    theme::set_backdrop(app.backdropBrush, dialog);
    if (!wallpaper)
        DeleteObject(bitmap);
}

// The icon in the notification area (the exe's own, art/launcher.ico): a click shows or hides the window, its menu Show/Hide and Exit.
constexpr UINT kTrayMessage = WM_APP + 5;
constexpr UINT kTrayShow = 1, kTrayExit = 2;

void TrayIcon(HWND dialog, DWORD action) {
    NOTIFYICONDATAW icon{sizeof(icon)};
    icon.hWnd = dialog;
    icon.uID = 1;
    if (action != NIM_DELETE) {
        icon.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        icon.uCallbackMessage = kTrayMessage;
        icon.hIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
        wcscpy_s(icon.szTip, L"BF3 VR launcher");
    }
    app.tray = Shell_NotifyIconW(action, &icon) ? action != NIM_DELETE : app.tray && action != NIM_DELETE;
}

void ShowFromTray(HWND dialog, bool show) {
    if (show) {
        ShowWindow(dialog, IsIconic(dialog) ? SW_RESTORE : SW_SHOW);
        SetForegroundWindow(dialog);
    } else {
        ShowWindow(dialog, SW_HIDE);
    }
}

void TrayMenu(HWND dialog) {
    const HMENU menu = CreatePopupMenu();
    const bool shown = IsWindowVisible(dialog) && !IsIconic(dialog);
    AppendMenuW(menu, MF_STRING, kTrayShow, shown ? L"Hide the launcher" : L"Show the launcher");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kTrayExit, L"Exit");
    POINT at{};
    GetCursorPos(&at);
    SetForegroundWindow(dialog);  // (else the menu stays open after a click elsewhere: Shell_NotifyIcon's documented quirk)
    const UINT picked = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, at.x, at.y, 0, dialog, nullptr);
    DestroyMenu(menu);
    PostMessageW(dialog, WM_NULL, 0, 0);
    if (picked == kTrayShow)
        ShowFromTray(dialog, !shown);
    else if (picked == kTrayExit)
        PostMessageW(dialog, WM_COMMAND, IDCANCEL, 0);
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
    // The owner's icon on the window too (the title bar's and the taskbar's; the exe's own in Explorer is the first icon resource).
    const HINSTANCE module = GetModuleHandleW(nullptr);
    SendMessageW(dialog, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(LoadImageW(module, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_SHARED)));
    SendMessageW(dialog, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(LoadImageW(module, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED)));
    if (app.shot.empty())
        TrayIcon(dialog, NIM_ADD);  // (never for --shot: a picture taken off-screen leaves nothing behind)
    Fit(dialog, true);
}

const UINT kTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");  // (Explorer restarted: the tray icon is put back)

INT_PTR CALLBACK DialogProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_INITDIALOG:
        InitWindow(dialog);
        SetDlgItemTextW(dialog, IDC_R_VERSION, Widen(std::string("Version ") + BF3VR_VERSION_TEXT).c_str());
        app.directory = ReadDirectoryAddress();
        InitList(dialog);
        InitSettingsList(dialog);
        SizeSettingsColumns(dialog);
        InitWeapons(dialog);
        LoadSettings(dialog);
        LoadInvites(dialog);
        FillList(dialog);
        Refresh(dialog);
        ShowPage(dialog, static_cast<Page>(lparam));
        BenchChanges(dialog);
        StartFetch(dialog);
        if (app.shot.empty()) {
            Say(dialog, L"Private servers only: never use BF3 VR on official or public servers, you could be banned.");
            SetTimer(dialog, kRefreshTimer, 2000, nullptr);
        }
        return TRUE;
    case WM_TIMER:
        Refresh(dialog);
        return TRUE;
    case kListMessage: {
        std::unique_ptr<std::string> answer(reinterpret_cast<std::string*>(lparam));
        app.fetching = false;
        app.fetchedAt = GetTickCount64();
        if (!answer->empty() && (*answer)[0] == '!') {
            app.directorySaid = answer->substr(1);
            app.directoryOk = false;
            app.servers.clear();
        } else {
            std::string why;
            int skipped = 0;
            app.directoryOk = serverlist::ReadDirectory(*answer, app.servers, &why, &skipped);
            if (app.directoryOk) {
                app.directorySaid = std::to_string(app.servers.size()) + (app.servers.size() == 1 ? " server" : " servers") + " listed";
                // The invited servers it lists, remembered as last seen (phase 6, option A); saved only when worth it (invites::kSeenStep).
                if (invites::Remember(app.invites, app.servers, static_cast<long long>(std::time(nullptr))))
                    invites::Save(invites::DefaultPath(), app.invites);
            } else
                app.directorySaid = "not a VR directory's answer (" + why + ")";
        }
        FillList(dialog);
        return TRUE;
    }
    case kHostMessage: {
        std::unique_ptr<HostLook> look(reinterpret_cast<HostLook*>(lparam));
        app.hostLooking = false;
        if (look->change != app.hostChange) {
            app.hostAt = 0;  // (begun before a change here: look again)
            StartHostLook(dialog);
            return TRUE;
        }
        app.hostAt = GetTickCount64();
        ShowHost(dialog, *look);
        return TRUE;
    }
    case kUpdateMessage: {
        const std::unique_ptr<UpdateSaid> said(reinterpret_cast<UpdateSaid*>(lparam));
        UpdateAnswered(dialog, *said);
        return TRUE;
    }
    case kSaidMessage: {
        std::unique_ptr<std::wstring> said(reinterpret_cast<std::wstring*>(lparam));
        if (!said->empty() && (*said)[0] == L'!')
            Fail(dialog, said->substr(1));
        else
            Say(dialog, *said);
        app.gameSetting = app.settingUp = false;
        ++app.hostChange;
        app.hostAt = 0;  // (look again now: the game or the stop changed what the page shows)
        StartHostLook(dialog);
        return TRUE;
    }
    case WM_NOTIFY: {
        const auto& note = *reinterpret_cast<const NMHDR*>(lparam);
        if (note.idFrom == IDC_S_LIST) {
            if (note.code == NM_CUSTOMDRAW)
                return Answer(dialog, DrawSettingsRows(*reinterpret_cast<NMLVCUSTOMDRAW*>(lparam)));
            if (note.code == LVN_ITEMCHANGED)
                SettingPicked(dialog, *reinterpret_cast<const NMLISTVIEW*>(lparam));
            return FALSE;
        }
        if (note.idFrom == IDC_W_LIST)
            return note.code == NM_CUSTOMDRAW ? Answer(dialog, DrawWeaponRows(*reinterpret_cast<NMLVCUSTOMDRAW*>(lparam))) : FALSE;
        if (note.idFrom != IDC_T_LIST)
            return FALSE;
        switch (note.code) {
        case NM_CUSTOMDRAW: return Answer(dialog, DrawRows(*reinterpret_cast<NMLVCUSTOMDRAW*>(lparam)));
        case LVN_COLUMNCLICK: SortBy(dialog, reinterpret_cast<const NMLISTVIEW*>(lparam)->iSubItem); return TRUE;
        case LVN_ITEMCHANGED: {
            const auto& change = *reinterpret_cast<const NMLISTVIEW*>(lparam);
            if (!app.filling && ((change.uNewState ^ change.uOldState) & LVIS_SELECTED))
                ShowSelected(dialog);
            return TRUE;
        }
        case NM_DBLCLK:
            if (reinterpret_cast<const NMITEMACTIVATE*>(lparam)->iItem >= 0)
                Join(dialog);
            return TRUE;
        default: return FALSE;
        }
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
        wchar_t kind[16]{};
        GetClassNameW(control, kind, 16);
        if (app.backdropBrush && _wcsicmp(kind, L"Static") == 0) {  // (a disabled or read-only edit asks here too: it keeps its box)
            // The window's picture under the caption, aligned to where the caption sits (its DC's own origin counted: PrintWindow's
            // children draw into the whole window's bitmap, offset), so the wallpaper through the panel runs on behind the words.
            POINT place{}, origin{};
            MapWindowPoints(control, dialog, &place, 1);
            LPtoDP(dc, &origin, 1);
            SetBrushOrgEx(dc, origin.x - place.x, origin.y - place.y, nullptr);
            SetBkMode(dc, TRANSPARENT);
            return reinterpret_cast<INT_PTR>(app.backdropBrush);
        }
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
        SizeColumns(dialog);
        SizeSettingsColumns(dialog);
        InvalidateRect(dialog, nullptr, TRUE);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDC_TAB_CAMPAIGN: OfferOriginal(dialog); break;
        case IDC_TAB_TOGETHER: ShowPage(dialog, kTogether); StartFetch(dialog); break;
        case IDC_TAB_SETTINGS: ShowPage(dialog, kSettings); break;
        case IDC_TAB_HOST: ShowPage(dialog, kHost); break;
        case IDC_H_START:
            // (Enter in the password box presses the page's default button, Start session: there it means Set.)
            if (GetFocus() == GetDlgItem(dialog, IDC_H_PASS))
                SetTypedPassword(dialog);
            else if (app.step == ready::Step::kSetUp)
                SetUpServer(dialog);
            else if (app.step == ready::Step::kJoin)
                JoinOwn(dialog);
            else if (app.step == ready::Step::kStart && GetWindowTextLengthW(GetDlgItem(dialog, IDC_H_PASS)) > 0)
                Fail(dialog, L"You typed a password that isn't set yet: press Set, or empty the box to keep the one you have.");
            else if (app.step == ready::Step::kStart)
                StartSession(dialog);
            break;
        case IDC_TAB_READY: ShowPage(dialog, kReady); break;
        case IDC_R_BOTS: ShowPage(dialog, kHost); break;
        case IDC_R_FRIEND:
            ShowPage(dialog, kTogether);
            StartFetch(dialog);
            Say(dialog, L"Paste the link your friend sent you, press Add invite, then Join in VR.");
            break;
        case IDC_R_UPDATE: CheckForUpdates(dialog); break;
        case IDC_R_FIX + ready::kGame:
        case IDC_R_FIX + ready::kVu:
        case IDC_R_FIX + ready::kActivated:
        case IDC_R_FIX + ready::kSteamVr:
        case IDC_R_FIX + ready::kMod: Fix(dialog, static_cast<ready::Item>(LOWORD(wparam) - IDC_R_FIX)); break;
        case IDC_H_PASSON: TogglePassword(dialog); break;
        case IDC_H_ROUND:
            if (MessageBoxW(dialog, L"Start a new round now? The one being played ends for everyone.", L"BF3 VR launcher", MB_YESNO | MB_ICONQUESTION) == IDYES)
                SetGame(dialog, L"round");
            break;
        case IDC_H_MAP:
        case IDC_H_MODE:
        case IDC_H_TICKETS:
        case IDC_H_COUNT: PickGame(dialog, LOWORD(wparam)); break;
        case IDC_H_STOP: StopServer(dialog); break;
        case IDC_H_INVITE: CopyInvite(dialog); break;
        case IDC_H_FOLDER: OpenPath(dialog, InstancePath(), false); break;
        case IDC_H_BOTS: NextBotLevel(dialog); break;
        case IDC_H_ADVANCED: ShowPage(dialog, kAdvanced); break;
        case IDC_H_RULES: ShowPage(dialog, kRules); break;
        case IDC_L_BACK: ShowPage(dialog, kHost); break;
        case IDC_A_BACK:
            // (Enter in a box presses the page's default button, Back: there it does nothing.)
            if (GetFocus() != GetDlgItem(dialog, IDC_A_GAMEPORT) &&
                GetFocus() != GetDlgItem(dialog, IDC_A_VUPORT) && GetFocus() != GetDlgItem(dialog, IDC_A_ADMINPORT))
                ShowPage(dialog, kHost);
            break;
        case IDC_H_SETPASS: SetTypedPassword(dialog); break;
        case IDC_H_RANDOM: SetRandomPassword(dialog); break;
        case IDC_A_BROWSE: PickInstance(dialog); break;
        case IDC_A_SETPORTS: SetPorts(dialog, false); break;
        case IDC_A_USUAL: SetPorts(dialog, true); break;
        case IDC_MINIMIZE: ShowWindow(dialog, SW_MINIMIZE); break;
        case IDC_C_START: StartCampaign(dialog); break;
        case IDC_C_LOG:
            if (Exists(Beside(L"bf3vr.log")))
                OpenPath(dialog, Beside(L"bf3vr.log"), true);
            else
                Say(dialog, L"No bf3vr.log yet: the mod writes it when the game starts with it.");
            break;
        case IDC_T_SEARCH:
            if (HIWORD(wparam) != EN_CHANGE)
                return FALSE;
            app.search = Narrow(WindowText(dialog, IDC_T_SEARCH));
            FillList(dialog);
            break;
        case IDC_T_VRONLY: {
            const HWND toggle = GetDlgItem(dialog, IDC_T_VRONLY);
            app.vrOnly = !theme::checked(toggle);
            theme::set_checked(toggle, app.vrOnly);
            InvalidateRect(toggle, nullptr, TRUE);
            FillList(dialog);
            break;
        }
        case IDC_T_ADD: AddInvite(dialog); break;
        case IDC_T_JOIN:
            // (Enter presses the page's default button, Join: in the link box it means Add, in the search box nothing.)
            if (GetFocus() == GetDlgItem(dialog, IDC_T_LINK))
                AddInvite(dialog);
            else if (GetFocus() != GetDlgItem(dialog, IDC_T_SEARCH))
                Join(dialog);
            break;
        case IDC_T_REFRESH: StartFetch(dialog); ShowStatus(dialog); break;
        case IDC_T_REMOVE: ForgetInvite(dialog); break;
        case IDC_S_SAVE:
            if (GetFocus() == GetDlgItem(dialog, IDC_S_VALUE))
                TypedSetting(dialog);  // (Enter in the value box: the value checked, and saved with the rest)
            SaveSettings(dialog);
            break;
        case IDC_S_UNDO: UndoSettings(dialog); break;
        case IDC_S_UP: StepSetting(dialog, 1); break;
        case IDC_S_DOWN: StepSetting(dialog, -1); break;
        case IDC_S_TOGGLE: StepSetting(dialog, 1); break;
        case IDC_S_DEFAULT:
            if (const int i = PickedSetting(dialog); i >= 0)
                SetPicked(dialog, settingsfile::Catalog()[static_cast<size_t>(i)].fallback);
            break;
        case IDC_S_VALUE:
            if (HIWORD(wparam) != EN_CHANGE)
                return FALSE;
            TypedSetting(dialog);
            break;
        case IDC_S_INI: OpenPath(dialog, Ini(), true); break;
        case IDC_S_FOLDER: OpenPath(dialog, app.dir, false); break;
        case IDC_S_REPORT:
            if (RunScript(dialog, L"session-report.ps1", L""))
                Say(dialog, L"The report's window says where the zip is: send it to the host yourself.");
            break;
        case IDCANCEL:
            KillTimer(dialog, kRefreshTimer);
            if (app.tray)
                TrayIcon(dialog, NIM_DELETE);
            EndDialog(dialog, 0);
            break;
        default: return FALSE;
        }
        return TRUE;
    case kTrayMessage:
        switch (LOWORD(lparam)) {
        case WM_LBUTTONUP: ShowFromTray(dialog, !IsWindowVisible(dialog) || IsIconic(dialog)); break;
        case WM_RBUTTONUP:
        case WM_CONTEXTMENU: TrayMenu(dialog); break;
        default: break;
        }
        return TRUE;
    case WM_DESTROY:
        if (app.tray)
            TrayIcon(dialog, NIM_DELETE);
        theme::set_backdrop(nullptr, nullptr);
        if (app.backdropBrush)
            DeleteObject(app.backdropBrush);
        if (app.backdrop)
            DeleteObject(app.backdrop);
        app.backdropBrush = nullptr;
        app.backdrop = nullptr;
        return FALSE;
    default:
        if (message == kTaskbarCreated && kTaskbarCreated && app.shot.empty()) {
            TrayIcon(dialog, NIM_ADD);
            return TRUE;
        }
        break;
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

    // Setup till this PC has all it needs and a server of its own; then the Host page.
    const bool server = Exists(InstancePath() / L"Admin" / L"Startup.txt");
    Page page = ready::Missing(LookAtPc()) || !server ? kReady : kHost;
    int count = 0;
    wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    for (int i = 1; arguments && i + 1 < count; ++i) {
        if (_wcsicmp(arguments[i], L"--page") == 0) {
            const wchar_t* p = arguments[++i];
            page = _wcsicmp(p, L"setup") == 0 ? kReady : _wcsicmp(p, L"together") == 0 ? kTogether : _wcsicmp(p, L"settings") == 0 ? kSettings : _wcsicmp(p, L"host") == 0 ? kHost : _wcsicmp(p, L"weapons") == 0 ? kWeapons : _wcsicmp(p, L"advanced") == 0 ? kAdvanced : _wcsicmp(p, L"rules") == 0 ? kRules : kCampaign;
        } else if (_wcsicmp(arguments[i], L"--shot") == 0) {
            app.shot = arguments[++i];
        } else if (_wcsicmp(arguments[i], L"--change") == 0 && i + 3 < count) {
            app.changes.push_back({arguments[i + 1], arguments[i + 2], arguments[i + 3]});
            i += 2;
        } else if (_wcsicmp(arguments[i], L"--save") == 0) {
            app.save = true;  // (no value; the loop reads an option only with one more word after it, so --save goes before --shot)
        }
    }
    LocalFree(arguments);

    const INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES};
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
            for (int k = 0; k < 200 && (k < 20 || app.fetching || app.hostLooking); ++k) {  // (half a second, longer while the directory or
                                                                                           // the server is asked: 5 s at most)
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
