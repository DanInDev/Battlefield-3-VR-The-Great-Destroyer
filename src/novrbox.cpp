#include "novrbox.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>

#include "log.h"

namespace novrbox {
namespace {

constexpr int kWidth = 560, kMargin = 24, kGap = 12;
constexpr COLORREF kBack = RGB(24, 26, 30), kEdge = RGB(220, 120, 40), kBright = RGB(255, 255, 255), kPlain = RGB(210, 214, 220), kDim = RGB(150, 155, 165);
constexpr UINT kChange = WM_APP + 1;  // wParam 1 show, 0 hide

std::mutex g_lock;
novr::Words g_words;  // under g_lock
RECT g_over{};        // under g_lock
std::atomic<bool> g_closed{false};
std::atomic<HWND> g_window{nullptr};
bool g_started = false;  // (the render thread's)
std::atomic<bool> g_want{false};

int Line(HDC dc, int x, int y, int width, int height, int weight, COLORREF colour, const std::string& text, bool draw) {
    HFONT font = CreateFontA(-height, 0, 0, 0, weight, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HGDIOBJ was = SelectObject(dc, font);
    RECT r{x, y, x + width, y};
    DrawTextA(dc, text.c_str(), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    r.right = x + width;
    if (draw) {
        SetTextColor(dc, colour);
        SetBkMode(dc, TRANSPARENT);
        DrawTextA(dc, text.c_str(), -1, &r, DT_WORDBREAK | DT_NOPREFIX);
    }
    SelectObject(dc, was);
    DeleteObject(font);
    return r.bottom - r.top;
}

float ScaleOf(HWND window) {
    HDC dc = GetDC(window);
    const int dots = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc)
        ReleaseDC(window, dc);
    return std::clamp(static_cast<float>(dots) / 96.0f, 1.0f, 4.0f);
}

void Place(HWND window) {
    novr::Words words;
    RECT over;
    {
        std::lock_guard hold(g_lock);
        words = g_words;
        over = g_over;
    }
    // (As big on a 4K monitor as on a small one: by the game's window too, not the monitor's dots alone, which a game not told of them reads as 96.)
    const float scale = std::max(ScaleOf(window), std::clamp(static_cast<float>(over.bottom - over.top) / 1080.0f, 1.0f, 3.0f));
    const int width = std::min(static_cast<int>(kWidth * scale), static_cast<int>(over.right - over.left)), height = Paint(nullptr, width, scale, words);
    SetPropW(window, L"scale", reinterpret_cast<HANDLE>(static_cast<INT_PTR>(scale * 1000.0f)));
    const int x = (over.left + over.right - width) / 2, y = over.top + (over.bottom - over.top - height) / 3;
    SetWindowPos(window, HWND_TOPMOST, x, y, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOCOPYBITS);
    InvalidateRect(window, nullptr, FALSE);
}

LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case kChange:
        if (g_want.load())
            Place(window);
        else
            ShowWindow(window, SW_HIDE);
        return 0;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        g_closed.store(true);
        ShowWindow(window, SW_HIDE);
        return 0;
    case WM_CLOSE:
        g_closed.store(true);
        ShowWindow(window, SW_HIDE);
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursorA(nullptr, IDC_ARROW));
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(window, &ps);
        RECT r;
        GetClientRect(window, &r);
        novr::Words words;
        {
            std::lock_guard hold(g_lock);
            words = g_words;
        }
        const float scale = static_cast<float>(reinterpret_cast<INT_PTR>(GetPropW(window, L"scale"))) / 1000.0f;
        Paint(dc, r.right, scale > 0.0f ? scale : 1.0f, words);
        EndPaint(window, &ps);
        return 0;
    }
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void Thread() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&Procedure), &self);
    WNDCLASSW wc{};
    wc.lpfnWndProc = Procedure;
    wc.hInstance = self;
    wc.lpszClassName = L"bf3vr_novr";
    RegisterClassW(&wc);
    // Owned by a window of its own that is never shown: the mod and other programs take a process's first visible window with no owner for the game's
    // (window.cpp, pad.cpp). Not by the game's: an owner on another thread ties the two threads' input together.
    HWND owner = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, self, nullptr);
    HWND window = owner ? CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"Battlefield 3 VR", WS_POPUP, 0, 0, 10, 10,
                                          owner, nullptr, self, nullptr)
                        : nullptr;
    if (!window) {
        Log("No headset: the box couldn't be made (Windows' error %lu)", GetLastError());
        return;
    }
    g_window.store(window);
    PostMessageW(window, kChange, 0, 0);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void Tell() {
    if (HWND window = g_window.load())
        PostMessageW(window, kChange, 0, 0);
}

}  // namespace

int Paint(HDC dc, int width, float scale, const novr::Words& words) {
    const bool draw = dc != nullptr;
    HDC on = draw ? dc : CreateCompatibleDC(nullptr);
    const auto px = [&](int v) { return static_cast<int>(static_cast<float>(v) * scale + 0.5f); };
    const int x = px(kMargin), inner = std::max(width - 2 * px(kMargin), 50);
    int height = 0;
    for (int pass = draw ? 0 : 1; pass < 2; ++pass) {  // (measured first, for the background, then drawn)
        const bool now = draw && pass == 1;
        if (now) {
            RECT all{0, 0, width, height};
            HBRUSH back = CreateSolidBrush(kBack), edge = CreateSolidBrush(kEdge);
            FillRect(on, &all, back);
            RECT top{0, 0, width, px(4)};
            FillRect(on, &top, edge);
            DeleteObject(back);
            DeleteObject(edge);
        }
        int y = px(kMargin);
        y += Line(on, x, y, inner, px(22), FW_SEMIBOLD, kBright, words.title, now) + px(kGap);
        y += Line(on, x, y, inner, px(17), FW_NORMAL, kPlain, words.what, now) + px(kGap);
        y += Line(on, x, y, inner, px(17), FW_SEMIBOLD, kBright, words.todo, now) + px(kGap);
        y += Line(on, x, y, inner, px(14), FW_NORMAL, kDim, words.foot, now) + px(kMargin);
        height = y;
    }
    if (!draw)
        DeleteDC(on);
    return height;
}

void Show(const novr::Words& words, HWND over) {
    RECT r{};
    if (!over || !GetWindowRect(over, &r) || r.right - r.left < 200 || r.bottom - r.top < 150)
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0);
    {
        std::lock_guard hold(g_lock);
        g_words = words;
        g_over = r;
    }
    g_closed.store(false);
    g_want.store(true);
    if (!g_started) {
        g_started = true;
        std::thread(Thread).detach();  // (lives as long as the game, as the mod's other threads)
    }
    Tell();
}

void Hide() {
    g_want.store(false);
    Tell();
}

bool Closed() { return g_closed.load(); }

}  // namespace novrbox
