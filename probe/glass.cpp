// Which way of asking Windows for frosted glass works on this machine, and what is there when it does not? Shows a striped page, puts
// a window over it for each way, and reads the screen: stripes that are still sharp mean clear, one even colour with light means frosted, black means refused.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <algorithm>
#include "../app/glass.h"
#include <windows.graphics.effects.h>
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "advapi32")
#pragma comment(lib, "ole32")
struct Accent { int state, flags; DWORD colour; int id; }; struct Attribute { int what; void* data; SIZE_T size; };
static void accent(HWND h, int state) { Accent a{state, 2, 0x01202020, 0}; Attribute d{19, &a, sizeof a}; ((BOOL(WINAPI*)(HWND, Attribute*))GetProcAddress(GetModuleHandleW(L"user32"), "SetWindowCompositionAttribute"))(h, &d); }
static LRESULT CALLBACK page(HWND h, UINT m, WPARAM w, LPARAM l) { if (m == WM_PAINT) { PAINTSTRUCT p; HDC d = BeginPaint(h, &p); RECT r; GetClientRect(h, &r); for (int x = 0; x < r.right; x += 20) { RECT s{x, 0, x + 20, r.bottom}; HBRUSH b = CreateSolidBrush(x / 20 % 2 ? RGB(240, 120, 60) : RGB(40, 180, 170)); FillRect(d, &s, b); DeleteObject(b); } EndPaint(h, &p); return 0; } return DefWindowProc(h, m, w, l); }
static bool awake; static LRESULT CALLBACK plain(HWND h, UINT m, WPARAM w, LPARAM l) { if (m == WM_NCACTIVATE && awake) w = TRUE; if (m == WM_NCCALCSIZE && w) return 0; if (m == WM_ERASEBKGND) { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; } return DefWindowProc(h, m, w, l); }
static void wait(DWORD ms) { for (ULONGLONG e = GetTickCount64() + ms; GetTickCount64() < e; Sleep(5)) { MSG m; while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); } } }
static void look(const char* name, HRESULT hr) { HDC s = GetDC(nullptr); int lo[3]{255, 255, 255}, hi[3]{}, sum[3]{}; for (int i = 0; i < 40; i++) { COLORREF c = GetPixel(s, 300 + i * 5, 300); int v[3]{GetRValue(c), GetGValue(c), GetBValue(c)}; for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); sum[k] += v[k]; } } ReleaseDC(nullptr, s); printf("GLASS %-46s 0x%08lX average %3d %3d %3d, from %3d %3d %3d to %3d %3d %3d\n", name, hr, sum[0] / 40, sum[1] / 40, sum[2] / 40, lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]); fflush(stdout); }
int main() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); DWORD v = 99, n = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RRF_RT_REG_DWORD, nullptr, &v, &n); printf("GLASS EnableTransparency %lu (99: not set)\n", v);
    for (auto& c : {std::pair{L"Page", page}, {L"Plain", plain}}) { WNDCLASSW w{}; w.lpfnWndProc = c.second; w.lpszClassName = c.first; w.hInstance = GetModuleHandle(nullptr); RegisterClassW(&w); }
    CreateWindowExW(WS_EX_TOPMOST, L"Page", L"", WS_POPUP | WS_VISIBLE, 0, 0, 1000, 700, nullptr, nullptr, nullptr, nullptr); wait(500); look("the page alone", 0);
    for (int way = 0; way < 8; way++) {
        const char* names[] = {"host backdrop, no redirection", "host backdrop, with redirection", "host backdrop + accent 5", "accent 3, blur behind", "accent 4, acrylic", "system backdrop acrylic, inactive", "system backdrop acrylic, told it is active", "system backdrop acrylic, no redirection, active"};
        awake = way >= 6; bool none = way == 0 || way == 2 || way == 7; HWND h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (none ? WS_EX_NOREDIRECTIONBITMAP : 0), L"Plain", L"", WS_POPUP, 200, 200, 500, 300, nullptr, nullptr, nullptr, nullptr); HRESULT hr = S_OK;
        if (way < 3) { if (way == 2) accent(h, 5); hr = glass::build(h); if (SUCCEEDED(hr)) glass::fit(500, 300, 22, 1); }
        if (way == 3 || way == 4) accent(h, way);
        if (way >= 5) { MARGINS m{-1, -1, -1, -1}; DwmExtendFrameIntoClientArea(h, &m); int t = 3; hr = DwmSetWindowAttribute(h, 38, &t, sizeof t); if (awake) SendMessage(h, WM_NCACTIVATE, TRUE, 0); }
        ShowWindow(h, SW_SHOWNOACTIVATE); wait(900); look(names[way], hr); glass::parts.pane.Reset(); glass::parts.target.Reset(); glass::parts.compositor.Reset(); glass::parts.w = 0; glass::parts.opacity = 0; DestroyWindow(h); wait(150);
    }
}
