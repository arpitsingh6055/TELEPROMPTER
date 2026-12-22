// Capture-exclusion and focus probe for a Windows overlay window.
// Every result comes from pixels, window handles or input counters, never from an API return value alone.
// Each protected case has an unprotected control, so a capture path that sees nothing cannot pass.
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <d3d11_4.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <dwmapi.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <atomic>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "comctl32")
#pragma comment(lib, "d3d11")
#pragma comment(lib, "dxgi")
#pragma comment(lib, "dcomp")
#pragma comment(lib, "dwmapi")
#pragma comment(lib, "advapi32")
#pragma comment(lib, "windowsapp")
using winrt::com_ptr;
namespace wgc = winrt::Windows::Graphics::Capture;
namespace wgd = winrt::Windows::Graphics::DirectX;

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x11
#endif

static FILE* g_out;
static void out(const char* f, ...) {
    va_list a; va_start(a, f); char b[2048]; vsnprintf(b, sizeof b, f, a); va_end(a);
    fputs(b, stdout); fflush(stdout); if (g_out) { fputs(b, g_out); fflush(g_out); }
}

// ---------- geometry ----------
static const RECT HUD{200, 150, 600, 390};              // 400 x 240 = 96000 px
static const int HUD_PX = 400 * 240;

// ---------- capture ----------
struct Shot { bool ok = false; HRESULT hr = S_OK; int magenta = 0, black = 0; };
static void classify(const BYTE* p, int pitch, int w, int h, RECT r, Shot& s) {
    r.left = std::max(0L, r.left); r.top = std::max(0L, r.top);
    r.right = std::min((LONG)w, r.right); r.bottom = std::min((LONG)h, r.bottom);
    for (LONG y = r.top; y < r.bottom; y++) for (LONG x = r.left; x < r.right; x++) {
        const BYTE* q = p + y * pitch + x * 4; int b = q[0], g = q[1], rr = q[2];
        if (rr > 150 && b > 150 && g < 160 && rr - g > 60) s.magenta++;
        else if (rr < 12 && g < 12 && b < 12) s.black++;
    }
    s.ok = true;
}
static void saveBmp(const std::string& n, const BYTE* p, int pitch, int w, int h) {
    if (n.empty()) return;
    CreateDirectoryA("shots", nullptr);
    FILE* f = fopen(("shots/" + n + ".bmp").c_str(), "wb"); if (!f) return;
    BITMAPFILEHEADER fh{}; BITMAPINFOHEADER ih{sizeof ih, w, -h, 1, 32};
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + w * h * 4;
    fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f);
    for (int y = 0; y < h; y++) fwrite(p + y * pitch, 4, w, f);
    fclose(f);
}
static Shot capGdi(RECT r, const std::string& save = "", HWND pw = nullptr) {
    Shot s; int w = GetSystemMetrics(SM_CXSCREEN), h = GetSystemMetrics(SM_CYSCREEN);
    if (pw) { RECT q; GetWindowRect(pw, &q); w = q.right - q.left; h = q.bottom - q.top; r = {0, 0, w, h}; }
    HDC sd = GetDC(nullptr), md = CreateCompatibleDC(sd);
    BITMAPINFO bi{{sizeof(BITMAPINFOHEADER), w, -h, 1, 32}}; void* bits;
    HBITMAP bm = CreateDIBSection(md, &bi, 0, &bits, nullptr, 0); auto old = SelectObject(md, bm);
    BOOL ok = pw ? PrintWindow(pw, md, 2 /*PW_RENDERFULLCONTENT*/) : BitBlt(md, 0, 0, w, h, sd, 0, 0, SRCCOPY | CAPTUREBLT);
    GdiFlush();
    if (ok) { classify((BYTE*)bits, w * 4, w, h, r, s); saveBmp(save, (BYTE*)bits, w * 4, w, h); }
    else s.hr = HRESULT_FROM_WIN32(GetLastError());
    SelectObject(md, old); DeleteObject(bm); DeleteDC(md); ReleaseDC(nullptr, sd); return s;
}

static com_ptr<ID3D11Device> g_dev; static com_ptr<ID3D11DeviceContext> g_ctx; static std::string g_adapter;
static void initD3D() {
    D3D_DRIVER_TYPE t[] = {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP};
    for (auto k : t) if (SUCCEEDED(D3D11CreateDevice(nullptr, k, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
        D3D11_SDK_VERSION, g_dev.put(), nullptr, g_ctx.put()))) { g_adapter = k == D3D_DRIVER_TYPE_WARP ? "WARP" : "hardware"; break; }
    if (g_dev) if (auto mt = g_ctx.try_as<ID3D11Multithread>()) mt->SetMultithreadProtected(TRUE);
}
static Shot readTex(ID3D11Texture2D* t, RECT r, const std::string& save) {
    Shot s; D3D11_TEXTURE2D_DESC d; t->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.MiscFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    com_ptr<ID3D11Texture2D> st; s.hr = g_dev->CreateTexture2D(&d, nullptr, st.put()); if (FAILED(s.hr)) return s;
    g_ctx->CopyResource(st.get(), t); D3D11_MAPPED_SUBRESOURCE m; s.hr = g_ctx->Map(st.get(), 0, D3D11_MAP_READ, 0, &m);
    if (FAILED(s.hr)) return s;
    if (r.right == 0) r = {0, 0, (LONG)d.Width, (LONG)d.Height};
    classify((BYTE*)m.pData, m.RowPitch, d.Width, d.Height, r, s); saveBmp(save, (BYTE*)m.pData, m.RowPitch, d.Width, d.Height);
    g_ctx->Unmap(st.get(), 0); return s;
}
static com_ptr<IDXGIOutputDuplication> g_dup; static com_ptr<ID3D11Texture2D> g_last; static HRESULT g_dupHr = E_PENDING;
static Shot capDup(RECT r, const std::string& save = "") {
    Shot s;
    if (!g_dup) {
        com_ptr<IDXGIAdapter> ad; g_dev.as<IDXGIDevice>()->GetAdapter(ad.put()); com_ptr<IDXGIOutput> o;
        g_dupHr = ad->EnumOutputs(0, o.put());
        if (SUCCEEDED(g_dupHr)) g_dupHr = o.as<IDXGIOutput1>()->DuplicateOutput(g_dev.get(), g_dup.put());
        if (FAILED(g_dupHr)) { g_dup = nullptr; s.hr = g_dupHr; return s; }
    }
    ULONGLONG end = GetTickCount64() + 700;
    while (GetTickCount64() < end) {
        DXGI_OUTDUPL_FRAME_INFO fi; com_ptr<IDXGIResource> res; HRESULT hr = g_dup->AcquireNextFrame(100, &fi, res.put());
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) continue;
        if (FAILED(hr)) { g_dup = nullptr; g_last = nullptr; s.hr = hr; return s; }
        if (fi.LastPresentTime.QuadPart || !g_last) {
            auto t = res.as<ID3D11Texture2D>();
            if (!g_last) { D3D11_TEXTURE2D_DESC d; t->GetDesc(&d); d.MiscFlags = 0; d.BindFlags = 0; d.Usage = D3D11_USAGE_DEFAULT; g_dev->CreateTexture2D(&d, nullptr, g_last.put()); }
            if (g_last) g_ctx->CopyResource(g_last.get(), t.get());
        }
        g_dup->ReleaseFrame();
    }
    if (!g_last) { s.hr = DXGI_ERROR_WAIT_TIMEOUT; return s; }
    return readTex(g_last.get(), r, save);
}
static Shot capWgc(HWND w, RECT r, const std::string& save = "") {   // w == null: primary monitor
    Shot s;
    try {
        auto f = winrt::get_activation_factory<wgc::GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
        wgc::GraphicsCaptureItem item{nullptr};
        if (w) winrt::check_hresult(f->CreateForWindow(w, winrt::guid_of<ABI::Windows::Graphics::Capture::IGraphicsCaptureItem>(), winrt::put_abi(item)));
        else winrt::check_hresult(f->CreateForMonitor(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), winrt::guid_of<ABI::Windows::Graphics::Capture::IGraphicsCaptureItem>(), winrt::put_abi(item)));
        com_ptr<::IInspectable> insp; winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(g_dev.as<IDXGIDevice>().get(), insp.put()));
        auto dev = insp.as<wgd::Direct3D11::IDirect3DDevice>();
        auto pool = wgc::Direct3D11CaptureFramePool::CreateFreeThreaded(dev, wgd::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, item.Size());
        auto ses = pool.CreateCaptureSession(item); ses.StartCapture();
        com_ptr<ID3D11Texture2D> last; ULONGLONG end = GetTickCount64() + 900;
        wgc::Direct3D11CaptureFrame keep{nullptr};
        while (GetTickCount64() < end) {
            if (auto fr = pool.TryGetNextFrame()) {
                auto acc = fr.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
                last = nullptr; winrt::check_hresult(acc->GetInterface(IID_PPV_ARGS(last.put())));
                if (keep) keep.Close(); keep = fr;
            } else Sleep(15);
        }
        if (last) s = readTex(last.get(), w ? RECT{0, 0, 0, 0} : r, save); else s.hr = DXGI_ERROR_WAIT_TIMEOUT;
        if (keep) keep.Close(); ses.Close(); pool.Close();
    } catch (winrt::hresult_error const& e) { s.hr = e.code(); }
    return s;
}

// ---------- message pump that stays alive while a worker captures ----------
static void pump(DWORD ms) {
    ULONGLONG end = GetTickCount64() + ms; MSG m;
    do { while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); } Sleep(5); } while (GetTickCount64() < end);
}
static void onWorker(std::function<void()> f) {
    std::atomic<bool> done = false; std::thread t([&] { winrt::init_apartment(); f(); done = true; });
    while (!done) pump(10); t.join();
}

// ---------- windows ----------
static HBRUSH g_mag, g_white; static std::atomic<int> g_clicks, g_wheels, g_acts;
static LRESULT CALLBACK hudProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_LBUTTONDOWN: g_clicks++; return 0;
    case WM_MOUSEWHEEL: g_wheels++; return 0;
    case WM_ACTIVATE: if (LOWORD(w)) g_acts++; break;
    case WM_MOUSEACTIVATE: if (GetWindowLongPtr(h, GWL_EXSTYLE) & WS_EX_NOACTIVATE) return MA_NOACTIVATE; break;
    }
    return DefWindowProc(h, m, w, l);
}
enum Render { GDI, LWA, ULW, DCOMP };
struct Win { HWND h = nullptr; com_ptr<IDXGISwapChain1> sc; com_ptr<IDCompositionDevice> dc; com_ptr<IDCompositionTarget> tg; com_ptr<IDCompositionVisual> v; ~Win() { v = nullptr; tg = nullptr; dc = nullptr; sc = nullptr; if (h) DestroyWindow(h); } };
static const DWORD BASE = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
static void makeWin(Win& W, DWORD ex, Render r, HWND owner = nullptr, RECT rc = HUD) {
    if (r == LWA || r == ULW) ex |= WS_EX_LAYERED;
    if (r == DCOMP) ex |= WS_EX_NOREDIRECTIONBITMAP;
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    W.h = CreateWindowEx(ex, L"ProbeHud", L"probe-hud", WS_POPUP, rc.left, rc.top, w, h, owner, nullptr, GetModuleHandle(nullptr), nullptr);
    if (r == LWA) SetLayeredWindowAttributes(W.h, 0, 180, LWA_ALPHA);
    if (r == ULW) {
        HDC sd = GetDC(nullptr), md = CreateCompatibleDC(sd); BITMAPINFO bi{{sizeof(BITMAPINFOHEADER), w, -h, 1, 32}}; DWORD* px;
        HBITMAP bm = CreateDIBSection(md, &bi, 0, (void**)&px, nullptr, 0); for (int i = 0; i < w * h; i++) px[i] = 0xB4B400B4;
        auto old = SelectObject(md, bm); POINT z{0, 0}; SIZE sz{w, h}; BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(W.h, sd, nullptr, &sz, md, &z, 0, &bf, ULW_ALPHA); SelectObject(md, old); DeleteObject(bm); DeleteDC(md); ReleaseDC(nullptr, sd);
    }
    if (r == DCOMP) {
        com_ptr<IDXGIAdapter> ad; g_dev.as<IDXGIDevice>()->GetAdapter(ad.put()); com_ptr<IDXGIFactory2> f; ad->GetParent(IID_PPV_ARGS(f.put()));
        DXGI_SWAP_CHAIN_DESC1 d{(UINT)w, (UINT)h, DXGI_FORMAT_B8G8R8A8_UNORM, FALSE, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 2, DXGI_SCALING_STRETCH, DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, DXGI_ALPHA_MODE_PREMULTIPLIED};
        winrt::check_hresult(f->CreateSwapChainForComposition(g_dev.get(), &d, nullptr, W.sc.put()));
        com_ptr<ID3D11Texture2D> bb; W.sc->GetBuffer(0, IID_PPV_ARGS(bb.put())); com_ptr<ID3D11RenderTargetView> rt; g_dev->CreateRenderTargetView(bb.get(), nullptr, rt.put());
        float c[4] = {.7f, 0, .7f, .7f}; g_ctx->ClearRenderTargetView(rt.get(), c); W.sc->Present(0, 0);
        winrt::check_hresult(DCompositionCreateDevice(g_dev.as<IDXGIDevice>().get(), IID_PPV_ARGS(W.dc.put())));
        winrt::check_hresult(W.dc->CreateTargetForHwnd(W.h, TRUE, W.tg.put())); W.dc->CreateVisual(W.v.put()); W.v->SetContent(W.sc.get()); W.tg->SetRoot(W.v.get()); W.dc->Commit();
    }
}
static void show(HWND h) { ShowWindow(h, SW_SHOWNOACTIVATE); UpdateWindow(h); pump(250); }
static DWORD aff(HWND h) { DWORD a = 0xFFFF; GetWindowDisplayAffinity(h, &a); return a; }
static HWND g_backdrop;

static std::string cell(const Shot& s) {
    char b[80]; if (!s.ok) sprintf_s(b, "ERR 0x%08X", (unsigned)s.hr);
    else sprintf_s(b, "%d mag / %d blk", s.magenta, s.black); return b;
}
static void row(const char* name, const char* prot, HWND h, const char* set, bool save = false) {
    Shot g, d, m, w, p; std::string n = save ? std::string(name) + "_" + prot : ""; for (auto& c : n) if (!isalnum((unsigned char)c)) c = '_';
    onWorker([&] { g = capGdi(HUD, n.empty() ? n : n + "_gdi"); d = capDup(HUD, n.empty() ? n : n + "_dxgi"); m = capWgc(nullptr, HUD, n.empty() ? n : n + "_wgc"); w = capWgc(h, HUD); });
    p = capGdi(HUD, "", h);
    out("| %s | %s | %s | 0x%X | %s | %s | %s | %s | %s |\n", name, prot, set, aff(h), cell(g).c_str(), cell(d).c_str(), cell(m).c_str(), cell(w).c_str(), cell(p).c_str());
}
static std::string setAff(HWND h, DWORD a) { SetLastError(0); BOOL ok = SetWindowDisplayAffinity(h, a); DWORD e = GetLastError(); char b[64]; if (ok) return "ok"; sprintf_s(b, "FAIL %lu", e); return b; }
static void head(const char* t) { out("\n### %s\n\n| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |\n| --- | --- | --- | --- | --- | --- | --- | --- | --- |\n", t); }

// ---------- focus target process ----------
struct Shared { volatile LONG ready, keys, clicks, wheels, deact; HWND hwnd; };
static Shared* g_sh;
static LRESULT CALLBACK tgtProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_KEYDOWN: InterlockedIncrement(&g_sh->keys); return 0;
    case WM_LBUTTONDOWN: InterlockedIncrement(&g_sh->clicks); return 0;
    case WM_MOUSEWHEEL: InterlockedIncrement(&g_sh->wheels); return 0;
    case WM_ACTIVATE: if (!LOWORD(w)) InterlockedIncrement(&g_sh->deact); break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(h, m, w, l);
}
static Shared* mapShared() { HANDLE m = CreateFileMapping(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 4096, L"Local\\ProbeShared"); return (Shared*)MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, 0); }
static int targetMain() {
    g_sh = mapShared(); WNDCLASS wc{}; wc.lpfnWndProc = tgtProc; wc.hInstance = GetModuleHandle(nullptr); wc.lpszClassName = L"ProbeTarget"; wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); RegisterClass(&wc);
    HWND h = CreateWindowEx(0, L"ProbeTarget", L"probe-target (stands in for the slide deck)", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 60, 760, 560, nullptr, nullptr, wc.hInstance, nullptr);
    SetForegroundWindow(h); g_sh->hwnd = h; g_sh->ready = 1; MSG m; while (GetMessage(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessage(&m); } return 0;
}
static void mouse(int x, int y, DWORD flags, int data = 0) {
    INPUT i{}; i.type = INPUT_MOUSE; i.mi.dx = MulDiv(x, 65535, GetSystemMetrics(SM_CXSCREEN) - 1); i.mi.dy = MulDiv(y, 65535, GetSystemMetrics(SM_CYSCREEN) - 1); i.mi.mouseData = data;
    i.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE | flags; SendInput(1, &i, sizeof i);
}
static void key(WORD vk) { INPUT i[2]{}; i[0].type = i[1].type = INPUT_KEYBOARD; i[0].ki.wVk = i[1].ki.wVk = vk; i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof *i); }
static std::vector<HWND> g_fg; static void CALLBACK onFg(HWINEVENTHOOK, DWORD, HWND h, LONG, LONG, DWORD, DWORD) { g_fg.push_back(h); }
static void focusRow(const char* name, DWORD ex, Render r, bool protect) {
    HWND t = g_sh->hwnd; Win W; makeWin(W, ex, r); std::string set = protect ? setAff(W.h, WDA_EXCLUDEFROMCAPTURE) : "-"; show(W.h);
    mouse(120, 80, MOUSEEVENTF_LEFTDOWN); mouse(120, 80, MOUSEEVENTF_LEFTUP); pump(200);            // user clicks the deck's title bar
    bool fg0 = GetForegroundWindow() == t; g_clicks = g_wheels = g_acts = 0; g_sh->keys = g_sh->clicks = g_sh->wheels = g_sh->deact = 0; g_fg.clear();
    int x = (HUD.left + HUD.right) / 2, y = (HUD.top + HUD.bottom) / 2;
    POINT pt{x, y}; HWND wfp = WindowFromPoint(pt);
    mouse(x, y, MOUSEEVENTF_LEFTDOWN); mouse(x, y, MOUSEEVENTF_LEFTUP); pump(150); mouse(x, y, MOUSEEVENTF_WHEEL, (DWORD)-120); pump(150);
    key(VK_RIGHT); pump(200); bool fg1 = GetForegroundWindow() == t;
    out("| %s | %s | %s | %s | %d / %d | %ld / %ld | %ld | %ld | %zu | %s |\n", name, set.c_str(), fg0 ? "deck" : "other", wfp == W.h ? "HUD" : wfp == t ? "deck" : "other",
        g_clicks.load(), g_wheels.load(), g_sh->clicks, g_sh->wheels, g_sh->keys, g_sh->deact, g_fg.size(), fg1 ? "deck" : GetForegroundWindow() == W.h ? "HUD" : "other");
}

// ---------- secondary windows ----------
struct Seen { std::wstring cls; DWORD a; bool vis; HWND h; };
static std::vector<Seen> ownWindows() {
    std::vector<Seen> v; EnumWindows([](HWND h, LPARAM l) -> BOOL { DWORD p; GetWindowThreadProcessId(h, &p); if (p == GetCurrentProcessId() && IsWindowVisible(h)) { wchar_t c[64]; GetClassName(h, c, 64); ((std::vector<Seen>*)l)->push_back({c, aff(h), true, h}); } return TRUE; }, (LPARAM)&v); return v;
}
static HHOOK g_hook; static DWORD g_hookErr; static BOOL g_hookOk;
static LRESULT CALLBACK onCreate(int c, WPARAM w, LPARAM l) {   // applies protection to every new top-level window on this thread before it is shown
    if (c == HC_ACTION) { auto* m = (CWPRETSTRUCT*)l; if (m->message == WM_CREATE && !(GetWindowLongPtr(m->hwnd, GWL_STYLE) & WS_CHILD)) { g_hookOk = SetWindowDisplayAffinity(m->hwnd, WDA_EXCLUDEFROMCAPTURE); g_hookErr = GetLastError(); } }
    return CallNextHookEx(g_hook, c, w, l);
}
static void CALLBACK onObj(HWINEVENTHOOK, DWORD, HWND h, LONG o, LONG, DWORD, DWORD) { if (o == OBJID_WINDOW && h && !(GetWindowLongPtr(h, GWL_STYLE) & WS_CHILD) && aff(h) == 0) { g_hookOk = SetWindowDisplayAffinity(h, WDA_EXCLUDEFROMCAPTURE); g_hookErr = GetLastError(); } }
static void menuCase(const char* name, bool hook) {
    Win W; makeWin(W, BASE, GDI); setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h);
    HMENU mn = CreatePopupMenu(); for (int i = 0; i < 8; i++) AppendMenu(mn, MF_STRING, 100 + i, L"Transparency preset, a wide menu item"); MENUINFO mi{sizeof mi, MIM_BACKGROUND}; mi.hbrBack = g_mag; SetMenuInfo(mn, &mi);
    HWINEVENTHOOK we = hook ? SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_SHOW, GetModuleHandle(nullptr), onObj, GetCurrentProcessId(), 0, WINEVENT_INCONTEXT) : nullptr; g_hookOk = FALSE; g_hookErr = we ? 0 : GetLastError();
    std::thread t([&] {
        winrt::init_apartment(); Sleep(700); HWND m = FindWindow(L"#32768", nullptr); RECT r{}; GetWindowRect(m, &r); DWORD a = aff(m);
        Shot g = capGdi(r, hook ? "menu_hook" : "menu_plain"), d = capDup(r), w = capWgc(nullptr, r); LONG_PTR ex = GetWindowLongPtr(m, GWL_EXSTYLE);
        out("| %s | found %d, ex 0x%llX | 0x%X | %s | %s | %s |\n", name, m != nullptr, (long long)ex, a, cell(g).c_str(), cell(d).c_str(), cell(w).c_str());
        if (!hook) { std::string s = setAff(m, WDA_EXCLUDEFROMCAPTURE); Sleep(300); g = capGdi(r); d = capDup(r); w = capWgc(nullptr, r); out("| popup menu, affinity set after it opened | %s | 0x%X | %s | %s | %s |\n", s.c_str(), aff(m), cell(g).c_str(), cell(d).c_str(), cell(w).c_str()); }
        PostMessage(W.h, WM_CANCELMODE, 0, 0); Sleep(100); if (IsWindow(m) && IsWindowVisible(m)) key(VK_ESCAPE);
    });
    TrackPopupMenuEx(mn, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_NOANIMATION, 220, 200, W.h, nullptr); while (WaitForSingleObject(t.native_handle(), 10) == WAIT_TIMEOUT) pump(10); t.join();
    if (we) UnhookWinEvent(we); DestroyMenu(mn);
}

static LONG regDword(const wchar_t* n) { DWORD v = 0, c = 4; RegGetValue(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", n, RRF_RT_REG_DWORD, nullptr, &v, &c); return v; }
static std::wstring regStr(const wchar_t* n) { wchar_t b[128] = L""; DWORD c = sizeof b; RegGetValue(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", n, RRF_RT_REG_SZ, nullptr, b, &c); return b; }

int main(int argc, char** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (argc > 1 && !strcmp(argv[1], "--target")) return targetMain();
    winrt::init_apartment(winrt::apartment_type::single_threaded); fopen_s(&g_out, "results.md", "w"); initD3D();
    g_mag = CreateSolidBrush(RGB(255, 0, 255)); g_white = CreateSolidBrush(RGB(255, 255, 255));
    WNDCLASS wc{}; wc.lpfnWndProc = hudProc; wc.hInstance = GetModuleHandle(nullptr); wc.hbrBackground = g_mag; wc.lpszClassName = L"ProbeHud"; RegisterClass(&wc);
    wc.lpfnWndProc = DefWindowProc; wc.hbrBackground = g_white; wc.lpszClassName = L"ProbeBackdrop"; RegisterClass(&wc);
    BOOL dwm = FALSE; DwmIsCompositionEnabled(&dwm); DISPLAY_DEVICE dd{sizeof dd}; EnumDisplayDevices(nullptr, 0, &dd, 0);
    out("## %ls, build %ls.%ld\n\nScreen %dx%d, display adapter \"%ls\", D3D %s, DWM composing %d, remote session %d, monitors %d\n", regStr(L"ProductName").c_str(), regStr(L"CurrentBuildNumber").c_str(), regDword(L"UBR"),
        GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), dd.DeviceString, g_adapter.c_str(), dwm, GetSystemMetrics(SM_REMOTESESSION), GetSystemMetrics(SM_CMONITORS));
    out("\nHUD area is %d px. Magenta = HUD content visible in the capture. Black = blanked area.\n", HUD_PX);
    g_backdrop = CreateWindowEx(WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"ProbeBackdrop", L"probe-backdrop", WS_POPUP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, wc.hInstance, nullptr); show(g_backdrop);

    { HWND w = WindowFromPoint({400, 270}); if (w != g_backdrop) { w = GetAncestor(w, GA_ROOT); wchar_t c[128] = L"", t[128] = L"", e[MAX_PATH] = L"?"; DWORD pid = 0, n = MAX_PATH; GetClassName(w, c, 128); GetWindowText(w, t, 128); GetWindowThreadProcessId(w, &pid); HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (p) QueryFullProcessImageName(p, 0, e, &n);
      out("\nINVALID MONITOR RESULTS: the test area is covered by class `%ls`, title `%ls`, process `%ls`.\n", c, t, e); } }
    key(VK_ESCAPE); pump(300);
    head("A. Window construction against capture path");
    struct V { const char* n; DWORD ex; Render r; } vs[] = {{"plain popup", BASE, GDI}, {"layered, uniform alpha", BASE, LWA}, {"layered, UpdateLayeredWindow", BASE, ULW}, {"DirectComposition, per-pixel alpha", BASE, DCOMP},
        {"layered + transparent (click-through)", BASE | WS_EX_TRANSPARENT, LWA}, {"DirectComposition + transparent", BASE | WS_EX_TRANSPARENT, DCOMP}};
    for (auto& v : vs) {
        { Win W; makeWin(W, v.ex, v.r); show(W.h); row(v.n, "none (control)", W.h, "-", true); } pump(150);
        { Win W; makeWin(W, v.ex, v.r); auto s = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h); row(v.n, "EXCLUDE", W.h, s.c_str(), true); } pump(150);
        { Win W; makeWin(W, v.ex, v.r); auto s = setAff(W.h, WDA_MONITOR); show(W.h); row(v.n, "MONITOR", W.h, s.c_str(), v.r == GDI); } pump(150);
    }
    head("B. Lifecycle: does protection survive, and does it reach related windows");
    { Win W; makeWin(W, BASE, DCOMP); auto s = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h); ShowWindow(W.h, SW_HIDE); pump(200); show(W.h); row("hide then show", "EXCLUDE", W.h, s.c_str());
      SetWindowPos(W.h, HWND_TOPMOST, HUD.left, HUD.top, 400, 240, SWP_NOACTIVATE | SWP_FRAMECHANGED); pump(200); row("SetWindowPos + FRAMECHANGED", "EXCLUDE", W.h, s.c_str()); 
      SetWindowLongPtr(W.h, GWL_EXSTYLE, GetWindowLongPtr(W.h, GWL_EXSTYLE) | WS_EX_LAYERED | WS_EX_TRANSPARENT); SetLayeredWindowAttributes(W.h, 0, 255, LWA_ALPHA); pump(250); row("DComp, layered+transparent added while live", "EXCLUDE", W.h, s.c_str());
      SetWindowLongPtr(W.h, GWL_EXSTYLE, GetWindowLongPtr(W.h, GWL_EXSTYLE) & ~(LONG_PTR)(WS_EX_LAYERED | WS_EX_TRANSPARENT)); pump(250); row("DComp, layered+transparent removed again", "EXCLUDE", W.h, s.c_str()); } pump(150);
    struct Fix { const char* n; int k; } fixes[] = {{"hidden, shown, nothing else", 0}, {"hidden, shown, EXCLUDE set again after show", 1}, {"hidden, NONE then EXCLUDE while hidden, shown", 2}, {"hidden, shown, NONE then EXCLUDE after show", 3}, {"DWM cloak and uncloak instead of hide", 4}, {"moved off screen and back instead of hide", 5}};
    for (Render r : {GDI, DCOMP}) for (auto& f : fixes) {
        Win W; makeWin(W, BASE, r); auto s = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h);
        if (f.k == 4) { BOOL c = TRUE; HRESULT hr = DwmSetWindowAttribute(W.h, DWMWA_CLOAK, &c, sizeof c); pump(250); c = FALSE; DwmSetWindowAttribute(W.h, DWMWA_CLOAK, &c, sizeof c); if (FAILED(hr)) s = "cloak failed"; }
        else if (f.k == 5) { SetWindowPos(W.h, nullptr, -4000, -4000, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); pump(250); SetWindowPos(W.h, nullptr, HUD.left, HUD.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); }
        else { ShowWindow(W.h, SW_HIDE); pump(250); if (f.k == 2) { setAff(W.h, WDA_NONE); s = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); } show(W.h); if (f.k == 3) setAff(W.h, WDA_NONE); if (f.k == 1 || f.k == 3) s = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); }
        pump(250); row((std::string(r == GDI ? "GDI: " : "DComp: ") + f.n).c_str(), "EXCLUDE", W.h, s.c_str(), f.k == 0);
    } pump(150);
    { Win W; makeWin(W, BASE, DCOMP); auto s = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h); SetWindowLongPtr(W.h, GWL_EXSTYLE, GetWindowLongPtr(W.h, GWL_EXSTYLE) | WS_EX_LAYERED | WS_EX_TRANSPARENT); SetLayeredWindowAttributes(W.h, 0, 255, LWA_ALPHA); pump(250);
      row("DComp never hidden: click-through added after EXCLUDE", "EXCLUDE", W.h, s.c_str()); auto s2 = setAff(W.h, WDA_EXCLUDEFROMCAPTURE); row("same window, EXCLUDE set again while click-through", "EXCLUDE", W.h, s2.c_str());
      SetWindowLongPtr(W.h, GWL_EXSTYLE, GetWindowLongPtr(W.h, GWL_EXSTYLE) & ~(LONG_PTR)(WS_EX_LAYERED | WS_EX_TRANSPARENT)); pump(250); row("same window, click-through removed", "EXCLUDE", W.h, s.c_str()); } pump(150);
    { Win W; makeWin(W, BASE, DCOMP); setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h); HTHUMBNAIL th; HRESULT hr = DwmRegisterThumbnail(g_backdrop, W.h, &th); DWM_THUMBNAIL_PROPERTIES tp{}; tp.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_VISIBLE; tp.rcDestination = {620, 450, 1020, 690}; tp.fVisible = TRUE; if (SUCCEEDED(hr)) DwmUpdateThumbnailProperties(th, &tp); pump(300);
      Shot a, b; onWorker([&] { a = capGdi(tp.rcDestination); b = capDup(tp.rcDestination, "thumbnail_of_protected_hud"); }); out("| DWM thumbnail of a protected HUD, drawn in an unprotected window | EXCLUDE on HUD | thumbnail hr 0x%X | 0x11 | %s | %s | - | - | - |\n", (unsigned)hr, cell(a).c_str(), cell(b).c_str()); if (SUCCEEDED(hr)) DwmUnregisterThumbnail(th); } pump(150);
    { Win O; makeWin(O, BASE, GDI, nullptr, {700, 500, 900, 600}); setAff(O.h, WDA_EXCLUDEFROMCAPTURE); show(O.h); Win W; makeWin(W, BASE, GDI, O.h); show(W.h); row("owned popup, only its owner protected", "none on popup", W.h, "-"); } pump(150);
    { Win W; makeWin(W, BASE, GDI); setAff(W.h, WDA_EXCLUDEFROMCAPTURE); HWND c = CreateWindowEx(0, L"ProbeHud", L"c", WS_CHILD | WS_VISIBLE, 0, 0, 200, 100, W.h, nullptr, wc.hInstance, nullptr); auto s = setAff(c, WDA_EXCLUDEFROMCAPTURE); show(W.h); row("WS_CHILD inside protected parent", "EXCLUDE on parent", W.h, ("child: " + s).c_str()); } pump(150);
    out("\n### B2. Sharing one window through Windows.Graphics.Capture\n\n| window offered for sharing | ex-style | result |\n| --- | --- | --- |\n");
    struct S2 { const char* n; DWORD st, ex; DWORD a; } ss[] = {{"ordinary overlapped window", WS_OVERLAPPEDWINDOW, 0, 0}, {"ordinary overlapped window, EXCLUDE", WS_OVERLAPPEDWINDOW, 0, 0x11}, {"popup", WS_POPUP, 0, 0}, {"popup, EXCLUDE", WS_POPUP, 0, 0x11}, {"popup TOPMOST", WS_POPUP, WS_EX_TOPMOST, 0}, {"popup TOOLWINDOW", WS_POPUP, WS_EX_TOOLWINDOW, 0}, {"popup NOACTIVATE", WS_POPUP, WS_EX_NOACTIVATE, 0}, {"popup NOACTIVATE + APPWINDOW", WS_POPUP, WS_EX_NOACTIVATE | WS_EX_APPWINDOW, 0}};
    ShowWindow(g_backdrop, SW_HIDE);
    for (auto& q : ss) { HWND h = CreateWindowEx(q.ex, L"ProbeHud", L"probe-share", q.st, 200, 150, 400, 240, nullptr, nullptr, wc.hInstance, nullptr); if (q.a) setAff(h, q.a); show(h); Shot b; onWorker([&] { b = capWgc(h, HUD); }); out("| %s | 0x%X | %s |\n", q.n, (unsigned)GetWindowLongPtr(h, GWL_EXSTYLE), cell(b).c_str()); DestroyWindow(h); pump(80); }
    { HWND h = CreateWindowEx(0, L"ProbeBackdrop", L"probe-shared-doc", WS_OVERLAPPEDWINDOW, 100, 60, 760, 560, nullptr, nullptr, wc.hInstance, nullptr); show(h); Win W; makeWin(W, BASE, GDI); show(W.h); Shot b, c; onWorker([&] { b = capWgc(h, HUD, "window_share_with_unprotected_hud_on_top"); c = capGdi(HUD); }); out("| document window with an UNPROTECTED HUD floating over it | 0x0 | window share: %s; full screen at the same moment: %s |\n", cell(b).c_str(), cell(c).c_str()); DestroyWindow(h); }
    ShowWindow(g_backdrop, SW_SHOWNOACTIVATE); pump(200);

    out("\n### C. Secondary windows\n\n| case | set result / window | affinity | GDI BitBlt | DXGI duplication | WGC monitor |\n| --- | --- | --- | --- | --- | --- |\n");
    menuCase("popup menu of a protected window", false); pump(200); menuCase("popup menu, protected by an in-context WinEvent hook", true); out("\nHook result: set %d, last error %lu\n", g_hookOk, g_hookErr);
    out("\nAffinity of each visible top-level window while a protected HUD owns a combo list, a tooltip and a message box:\n\n");
    for (int pass = 0; pass < 2; pass++) {
        if (pass) g_hook = SetWindowsHookEx(WH_CALLWNDPROCRET, onCreate, nullptr, GetCurrentThreadId());
        Win W; makeWin(W, BASE, GDI); setAff(W.h, WDA_EXCLUDEFROMCAPTURE); show(W.h);
        HWND cb = CreateWindowEx(0, WC_COMBOBOX, L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 10, 10, 200, 200, W.h, nullptr, wc.hInstance, nullptr); SendMessage(cb, CB_ADDSTRING, 0, (LPARAM)L"Font A"); SendMessage(cb, CB_SHOWDROPDOWN, TRUE, 0);
        HWND tt = CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, nullptr, WS_POPUP | TTS_ALWAYSTIP, 0, 0, 0, 0, W.h, nullptr, wc.hInstance, nullptr); TOOLINFO ti{sizeof(TOOLINFO) - sizeof(void*)}; ti.uFlags = TTF_TRACK | TTF_ABSOLUTE; ti.hwnd = W.h; ti.lpszText = (LPWSTR)L"tooltip"; SendMessage(tt, TTM_ADDTOOL, 0, (LPARAM)&ti); SendMessage(tt, TTM_TRACKPOSITION, 0, MAKELPARAM(300, 420)); SendMessage(tt, TTM_TRACKACTIVATE, TRUE, (LPARAM)&ti); pump(200);
        std::thread t([&] { Sleep(600); for (auto& s : ownWindows()) if (s.h != g_backdrop) out("- %s: `%ls` affinity 0x%X\n", pass ? "with creation hook" : "no hook", s.cls.c_str(), s.a); HWND b = FindWindow(L"#32770", L"probe-box"); if (b) PostMessage(b, WM_CLOSE, 0, 0); });
        MessageBox(W.h, L"box", L"probe-box", MB_OK | MB_TOPMOST); t.join(); DestroyWindow(tt); if (pass) { UnhookWindowsHookEx(g_hook); g_hook = nullptr; }
    }

    out("\n### D. First-frame race, 60 windows each, GDI polled continuously\n\n| order | polls | polls that saw the HUD |\n| --- | --- | --- |\n");
    for (int mode = 0; mode < 3; mode++) {
        std::atomic<bool> stop = false; std::atomic<int> polls = 0, leaks = 0;
        std::thread t([&] { HDC sd = GetDC(nullptr); HDC md = CreateCompatibleDC(sd); BITMAPINFO bi{{sizeof(BITMAPINFOHEADER), 8, -8, 1, 32}}; DWORD* px; HBITMAP bm = CreateDIBSection(md, &bi, 0, (void**)&px, nullptr, 0); SelectObject(md, bm);
            while (!stop) { BitBlt(md, 0, 0, 8, 8, sd, 400, 270, SRCCOPY | CAPTUREBLT); GdiFlush(); polls++; if ((px[0] & 0xFFFFFF) == 0xFF00FF) leaks++; } DeleteDC(md); DeleteObject(bm); ReleaseDC(nullptr, sd); });
        for (int i = 0; i < 60; i++) { Win W; makeWin(W, BASE, GDI); if (mode == 0) SetWindowDisplayAffinity(W.h, WDA_EXCLUDEFROMCAPTURE); ShowWindow(W.h, SW_SHOWNOACTIVATE); UpdateWindow(W.h); if (mode) { pump(mode == 1 ? 20 : 120); SetWindowDisplayAffinity(W.h, WDA_EXCLUDEFROMCAPTURE); } pump(40); }
        stop = true; t.join(); out("| %s | %d | %d |\n", mode == 2 ? "show, then protect 120 ms later (control)" : mode ? "show, then protect 20 ms later" : "protect, then show", polls.load(), leaks.load());
    }

    // ---------- focus ----------
    ShowWindow(g_backdrop, SW_HIDE); pump(100); g_sh = mapShared(); memset(g_sh, 0, sizeof *g_sh); char self[MAX_PATH]; GetModuleFileNameA(nullptr, self, MAX_PATH); std::string cmd = std::string("\"") + self + "\" --target";
    STARTUPINFOA si{sizeof si}; PROCESS_INFORMATION pi{}; CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi); for (int i = 0; i < 100 && !g_sh->ready; i++) pump(50); pump(500);
    SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, onFg, 0, 0, WINEVENT_OUTOFCONTEXT);
    out("\n### E. Focus and input routing\n\nA second process stands in for the slide deck and has focus. The probe clicks the middle of the HUD, scrolls the wheel there, then presses Right Arrow.\n\n| HUD construction | protect | focus before | window under pointer | HUD clicks / wheels | deck clicks / wheels | deck keys | deck deactivations | foreground events | focus after |\n| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |\n");
    focusRow("control: topmost popup without NOACTIVATE", WS_EX_TOPMOST | WS_EX_TOOLWINDOW, GDI, true);
    focusRow("plain + NOACTIVATE", BASE, GDI, true); focusRow("DComp + NOACTIVATE", BASE, DCOMP, true);
    focusRow("DComp + TRANSPARENT only", BASE | WS_EX_TRANSPARENT, DCOMP, true); focusRow("layered + TRANSPARENT", BASE | WS_EX_TRANSPARENT, LWA, true); focusRow("DComp + layered + TRANSPARENT", BASE | WS_EX_TRANSPARENT | WS_EX_LAYERED, DCOMP, true);
    PostMessage(g_sh->hwnd, WM_CLOSE, 0, 0); WaitForSingleObject(pi.hProcess, 3000);
    out("\nProbe finished.\n"); fclose(g_out); ExitProcess(0);
}
