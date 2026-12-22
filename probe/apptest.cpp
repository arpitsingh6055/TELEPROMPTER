// End-to-end test of teleprompter.exe. It drives the real app with synthetic mouse and keyboard input over a static
// full-screen "deck" owned by another process, and compares whole captured frames with a baseline taken before the app started.
// Pass means: zero changed pixels in every capture path and state, no lost keystrokes, no focus change.
// The same app started with --visible is the positive control: if that shows no change, the run is void.
#define NOMINMAX
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <d3d11_4.h>
#include <dxgi1_2.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "d3d11")
#pragma comment(lib, "dxgi")
#pragma comment(lib, "windowsapp")
using winrt::com_ptr; namespace wgc = winrt::Windows::Graphics::Capture; namespace wgd = winrt::Windows::Graphics::DirectX;
struct Frame { int w = 0, h = 0; std::vector<DWORD> px; HRESULT hr = S_OK; };
static int SW, SH; static com_ptr<ID3D11Device> dev; static com_ptr<ID3D11DeviceContext> ctx; static int fails; static FILE* rep;
static void out(const char* f, ...) { va_list a; va_start(a, f); char b[1024]; vsnprintf(b, sizeof b, f, a); va_end(a); fputs(b, stdout); fflush(stdout); fputs(b, rep); fflush(rep); }
static const char* ok(bool b) { if (!b) fails++; return b ? "PASS" : "**FAIL**"; }

static Frame gdi() { Frame f; f.w = SW; f.h = SH; f.px.resize(SW * SH); HDC s = GetDC(nullptr), m = CreateCompatibleDC(s); BITMAPINFO bi{{sizeof(BITMAPINFOHEADER), SW, -SH, 1, 32}}; void* p; HBITMAP b = CreateDIBSection(m, &bi, 0, &p, nullptr, 0); auto o = SelectObject(m, b); if (!BitBlt(m, 0, 0, SW, SH, s, 0, 0, SRCCOPY | CAPTUREBLT)) f.hr = E_FAIL; GdiFlush(); memcpy(f.px.data(), p, f.px.size() * 4); SelectObject(m, o); DeleteObject(b); DeleteDC(m); ReleaseDC(nullptr, s); return f; }
static Frame read(ID3D11Texture2D* t) { Frame f; D3D11_TEXTURE2D_DESC d; t->GetDesc(&d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = d.MiscFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; com_ptr<ID3D11Texture2D> s; dev->CreateTexture2D(&d, nullptr, s.put()); ctx->CopyResource(s.get(), t); D3D11_MAPPED_SUBRESOURCE m; f.hr = ctx->Map(s.get(), 0, D3D11_MAP_READ, 0, &m); if (FAILED(f.hr)) return f; f.w = d.Width; f.h = d.Height; f.px.resize(f.w * f.h); for (int y = 0; y < f.h; y++) memcpy(&f.px[y * f.w], (BYTE*)m.pData + y * m.RowPitch, f.w * 4); ctx->Unmap(s.get(), 0); return f; }
static Frame dup() {      // a new duplication delivers the complete current desktop in its first frame
    com_ptr<IDXGIAdapter> a; dev.as<IDXGIDevice>()->GetAdapter(a.put()); com_ptr<IDXGIOutput> o; a->EnumOutputs(0, o.put()); com_ptr<IDXGIOutputDuplication> d; Frame f; if (!o) { f.hr = E_FAIL; return f; } f.hr = o.as<IDXGIOutput1>()->DuplicateOutput(dev.get(), d.put()); if (FAILED(f.hr)) return f;
    com_ptr<ID3D11Texture2D> keep; ULONGLONG end = GetTickCount64() + 350; while (GetTickCount64() < end) { DXGI_OUTDUPL_FRAME_INFO i; com_ptr<IDXGIResource> r; if (FAILED(d->AcquireNextFrame(60, &i, r.put()))) continue; if (i.LastPresentTime.QuadPart) { auto t = r.as<ID3D11Texture2D>(); if (!keep) { D3D11_TEXTURE2D_DESC q; t->GetDesc(&q); q.MiscFlags = q.BindFlags = 0; q.Usage = D3D11_USAGE_DEFAULT; dev->CreateTexture2D(&q, nullptr, keep.put()); } ctx->CopyResource(keep.get(), t.get()); } d->ReleaseFrame(); }
    if (!keep) { f.hr = DXGI_ERROR_WAIT_TIMEOUT; return f; } return read(keep.get());
}
static std::atomic<ULONGLONG> borderUntil{0};   // Windows draws its own yellow capture border while a WGC session runs
static Frame wgcap() {
    Frame out; borderUntil = ~0ull; struct End { ~End() { borderUntil = GetTickCount64() + 300; } } guard; try { auto f = winrt::get_activation_factory<wgc::GraphicsCaptureItem, IGraphicsCaptureItemInterop>(); wgc::GraphicsCaptureItem it{nullptr}; winrt::check_hresult(f->CreateForMonitor(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), winrt::guid_of<ABI::Windows::Graphics::Capture::IGraphicsCaptureItem>(), winrt::put_abi(it)));
        com_ptr<::IInspectable> in; winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(dev.as<IDXGIDevice>().get(), in.put())); auto pool = wgc::Direct3D11CaptureFramePool::CreateFreeThreaded(in.as<wgd::Direct3D11::IDirect3DDevice>(), wgd::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, it.Size()); auto s = pool.CreateCaptureSession(it); try { s.IsCursorCaptureEnabled(false); } catch (...) {} try { s.IsBorderRequired(false); } catch (...) {} s.StartCapture();
        wgc::Direct3D11CaptureFrame k{nullptr}; ULONGLONG end = GetTickCount64() + 450; while (GetTickCount64() < end) { if (auto fr = pool.TryGetNextFrame()) { if (k) k.Close(); k = fr; } else Sleep(10); } if (!k) out.hr = DXGI_ERROR_WAIT_TIMEOUT; else { com_ptr<ID3D11Texture2D> t; winrt::check_hresult(k.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>()->GetInterface(IID_PPV_ARGS(t.put()))); out = read(t.get()); k.Close(); } s.Close(); pool.Close(); } catch (winrt::hresult_error const& e) { out.hr = e.code(); } return out;
}
static int diff(const Frame& a, const Frame& b) { if (a.px.empty() || a.px.size() != b.px.size()) return -1; int n = 0; for (size_t i = 0; i < a.px.size(); i++) n += (a.px[i] & 0xFFFFFF) != (b.px[i] & 0xFFFFFF); return n; }
static void bmp(const char* n, const Frame& f) { if (f.px.empty()) return; CreateDirectoryA("shots", nullptr); FILE* o = fopen((std::string("shots/") + n + ".bmp").c_str(), "wb"); if (!o) return; BITMAPFILEHEADER h{0x4D42, (DWORD)(54 + f.px.size() * 4), 0, 0, 54}; BITMAPINFOHEADER i{40, f.w, -f.h, 1, 32}; fwrite(&h, 14, 1, o); fwrite(&i, 40, 1, o); fwrite(f.px.data(), 4, f.px.size(), o); fclose(o); }

struct Shared { volatile LONG ready, keys, clicks, wheels, deact; HWND h; }; static Shared* sh;
static Shared* shared() { return (Shared*)MapViewOfFile(CreateFileMapping(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 4096, L"Local\\AppTest"), FILE_MAP_ALL_ACCESS, 0, 0, 0); }
static LRESULT CALLBACK deckProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) { case WM_KEYDOWN: if (w == VK_RIGHT) InterlockedIncrement(&sh->keys); return 0; case WM_LBUTTONDOWN: InterlockedIncrement(&sh->clicks); return 0; case WM_MOUSEWHEEL: InterlockedIncrement(&sh->wheels); return 0; case WM_ACTIVATE: if (!LOWORD(w)) InterlockedIncrement(&sh->deact); break; case WM_SETCURSOR: SetCursor(nullptr); return TRUE; case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_PAINT: { PAINTSTRUCT p; HDC d = BeginPaint(h, &p); RECT r; GetClientRect(h, &r); FillRect(d, &r, (HBRUSH)GetStockObject(WHITE_BRUSH)); for (int y = 0; y < r.bottom; y += 40) for (int x = 0; x < r.right; x += 40) { RECT c{x, y, x + 20, y + 20}; HBRUSH b = CreateSolidBrush(RGB(60 + x * 150 / r.right, 90 + y * 120 / r.bottom, 200)); FillRect(d, &c, b); DeleteObject(b); } EndPaint(h, &p); return 0; } } return DefWindowProc(h, m, w, l);
}
static int deck() { sh = shared(); WNDCLASS c{}; c.lpfnWndProc = deckProc; c.hInstance = GetModuleHandle(nullptr); c.lpszClassName = L"Deck"; RegisterClass(&c); HWND h = CreateWindowEx(WS_EX_TOPMOST, L"Deck", L"deck", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr); SetForegroundWindow(h); sh->h = h; sh->ready = 1; MSG m; while (GetMessage(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessage(&m); } return 0; }
static void mouse(int x, int y, DWORD f, int d = 0) { INPUT i{}; i.type = INPUT_MOUSE; i.mi.dx = MulDiv(x, 65535, SW - 1); i.mi.dy = MulDiv(y, 65535, SH - 1); i.mi.mouseData = d; i.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE | f; SendInput(1, &i, sizeof i); }
static void click(POINT p) { mouse(p.x, p.y, 0); Sleep(40); mouse(p.x, p.y, MOUSEEVENTF_LEFTDOWN); Sleep(30); mouse(p.x, p.y, MOUSEEVENTF_LEFTUP); Sleep(120); }
static void keys(std::vector<WORD> v) { std::vector<INPUT> i; for (auto k : v) { INPUT n{}; n.type = INPUT_KEYBOARD; n.ki.wVk = k; i.push_back(n); } for (size_t k = v.size(); k--;) { INPUT n{}; n.type = INPUT_KEYBOARD; n.ki.wVk = v[k]; n.ki.dwFlags = KEYEVENTF_KEYUP; i.push_back(n); } SendInput((UINT)i.size(), i.data(), sizeof(INPUT)); Sleep(150); }
static HWND app; static PROCESS_INFORMATION pi;
static PROCESS_INFORMATION run(std::string c) { STARTUPINFOA s{sizeof s}; PROCESS_INFORMATION p{}; CreateProcessA(nullptr, c.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &s, &p); return p; }
static void start(const std::string& exe, const char* arg) { pi = run("\"" + exe + "\" " + arg); app = nullptr; for (int i = 0; i < 100 && !(app = FindWindow(L"TeleprompterHud", nullptr)); i++) Sleep(50); Sleep(600); }
static void stop() { PostMessage(app, WM_CLOSE, 0, 0); WaitForSingleObject(pi.hProcess, 4000); Sleep(250); }
static int state() { DWORD_PTR r = 0; SendMessageTimeout(app, WM_APP + 1, 0, 0, SMTO_ABORTIFHUNG, 1000, &r); return (int)r; }
static int words() { DWORD_PTR r = 0; SendMessageTimeout(app, WM_APP + 4, 0, 0, SMTO_ABORTIFHUNG, 1000, &r); return (int)r; }
static void script(const char* path, int n) { FILE* f = fopen(path, "wb"); fputs("# Test section\n", f); for (int i = 0; i < n; i++) fprintf(f, "word%d ", i); fputs("[pause]\n", f); fclose(f); }
static POINT at(int id) { DWORD_PTR r = 0; SendMessageTimeout(app, WM_APP + 2, id, 0, SMTO_ABORTIFHUNG, 1000, &r); return {(short)LOWORD(r), (short)HIWORD(r)}; }
enum { RESET = 1, FONT, OPACITY, SPEED, PLAY, PASTE, SNAP, LOCK, HIDE, CLOSE, SLIDER, ACK, BODY = 17 };
struct Wins { int n = 0, bad = 0; }; static Wins wins() { static DWORD pid; pid = pi.dwProcessId; Wins w; EnumWindows([](HWND h, LPARAM l) -> BOOL { DWORD p, a = 0; GetWindowThreadProcessId(h, &p); if (p == pid && IsWindowVisible(h)) { auto* q = (Wins*)l; q->n++; if (!GetWindowDisplayAffinity(h, &a) || a != 0x11) q->bad++; } return TRUE; }, (LPARAM)&w); return w; }
static Frame bg, bd, bw; static int sent;
static bool deckKey() { LONG k = sh->keys; keys({VK_RIGHT}); sent++; return sh->keys == k + 1; }
static void check(const char* name, bool shot = false) {
    Frame a = gdi(), b = dup(), c = wgcap(); int x = diff(a, bg), y = diff(b, bd), z = diff(c, bw); Wins w = wins(); bool key = deckKey(), fg = GetForegroundWindow() == sh->h;
    if (!fg) { HWND f = GetForegroundWindow(); wchar_t c[96] = L"", t[96] = L"", e[MAX_PATH] = L"?"; DWORD pid = 0, n = MAX_PATH; if (f) { GetClassName(f, c, 96); GetWindowText(f, t, 96); GetWindowThreadProcessId(f, &pid); if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) QueryFullProcessImageName(p, 0, e, &n); } out("| foreground is now class `%ls`, title `%ls`, process `%ls` | | | | | | | |\n", c, t, e); }
    out("| %s | %d | %d | %d | %d, unprotected %d | %s | %s | %s |\n", name, x, y, z, w.n, w.bad, key ? "yes" : "no", fg ? "deck" : "LOST", ok(!x && !y && !z && w.n == 1 && !w.bad && key && fg)); if (shot || x || y || z) bmp((std::string("app_") + (x || y || z ? "LEAK" : "protected")).c_str(), b);
}
int main(int argc, char** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); if (argc > 1 && !strcmp(argv[1], "--deck")) return deck();
    winrt::init_apartment(); rep = fopen("app-results.md", "w"); SW = GetSystemMetrics(SM_CXSCREEN); SH = GetSystemMetrics(SM_CYSCREEN); SetEnvironmentVariableA("TELEPROMPTER_TEST", "1"); D3D_DRIVER_TYPE t[] = {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}; for (auto k : t) if (SUCCEEDED(D3D11CreateDevice(nullptr, k, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, dev.put(), nullptr, ctx.put()))) break; ctx.as<ID3D11Multithread>()->SetMultithreadProtected(TRUE);
    std::string exe = argc > 1 ? argv[1] : "teleprompter.exe"; char self[MAX_PATH]; GetModuleFileNameA(nullptr, self, MAX_PATH); sh = shared(); keys({VK_ESCAPE}); auto dk = run(std::string("\"") + self + "\" --deck"); for (int i = 0; i < 100 && !sh->ready; i++) Sleep(50); Sleep(700); click({SW - 30, SH - 30}); Sleep(300);
    bg = gdi(); bd = dup(); bw = wgcap(); Frame g2 = gdi(), d2 = dup(), w2 = wgcap();
    out("## App test\n\nScreen %dx%d. Cells count changed pixels in the whole frame against a baseline taken before the app started.\n\n| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |\n| --- | --- | --- | --- | --- | --- | --- | --- |\n", SW, SH);
    int n1 = diff(g2, bg), n2 = diff(d2, bd), n3 = diff(w2, bw); out("| no app, baseline repeated (noise floor) | %d | %d | %d | - | - | - | %s |\n", n1, n2, n3, ok(!n1 && !n2 && !n3));

    start(exe, "--visible"); Sleep(1800); { Frame a = gdi(), b = dup(), c = wgcap(); int x = diff(a, bg), y = diff(b, bd), z = diff(c, bw); out("| **positive control**, app started with --visible | %d | %d | %d | %d | - | - | %s |\n", x, y, z, wins().n, ok(x > 50000 && y > 50000 && z > 50000)); out("| --visible: app's own check reports \"visible\" | | | | | | | %s |\n", ok((state() & 15) == 2)); bmp("ui_idle", a);
        click(at(PLAY)); mouse(SW - 30, SH - 30, 0); Sleep(4500); bmp("ui_playing", gdi()); click(at(PLAY)); click(at(FONT)); Sleep(200); bmp("ui_font", gdi()); click(at(OPACITY)); POINT s = at(SLIDER); RECT r; GetWindowRect(app, &r); click({r.left + 150, s.y}); Sleep(200); bmp("ui_opacity", gdi()); click({r.left + 420, s.y}); click(at(OPACITY)); keys({VK_CONTROL, VK_MENU, 'L'}); Sleep(3000); bmp("ui_locked", gdi()); keys({VK_CONTROL, VK_MENU, 'L'}); click(at(RESET)); } stop();

    std::atomic<bool> go = true; std::atomic<int> polls = 0, leaks = 0, skipped = 0; sh->deact = 0; sh->keys = 0; sent = 0; LONG clicks0 = sh->clicks, wheels0 = sh->wheels; std::thread mon([&] { bool saved = false; while (go) { ULONGLONG t = GetTickCount64(); if (t < borderUntil) { skipped++; Sleep(5); continue; } Frame f = gdi(); if (GetTickCount64() < borderUntil) { skipped++; continue; } polls++; if (diff(f, bg)) { leaks++; if (!saved) { int x0 = SW, y0 = SH, x1 = 0, y1 = 0; for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) if ((f.px[y * SW + x] ^ bg.px[y * SW + x]) & 0xFFFFFF) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } out("| first changed frame: area %d,%d to %d,%d | | | | | | | |\n", x0, y0, x1, y1); saved = true; bmp("leak_during_run", f); } } } });
    script("script-test.md", 200); start(exe, "script-test.md"); Sleep(1700); check("started with a script file", true); out("| script file loaded, %d of 200 words counted | | | | | | | %s |\n", words(), ok(words() == 200)); out("| app's own check reports \"hidden\" | | | | | | | %s |\n", ok((state() & 15) == 1));
    click(at(PLAY)); check("playing"); out("| play button started scrolling | | | | | | | %s |\n", ok(state() & 16)); int s0 = state() >> 8; click(at(PLAY));
    POINT b = at(BODY); mouse(b.x, b.y, 0); for (int i = 0; i < 3; i++) { mouse(b.x, b.y, MOUSEEVENTF_WHEEL, (DWORD)-120); Sleep(60); } Sleep(500); check("wheel scrolled"); out("| wheel moved the script, %d to %d px | | | | | | | %s |\n", s0, state() >> 8, ok((state() >> 8) > s0));
    click(at(FONT)); POINT s = at(SLIDER); click({s.x + 60, s.y}); check("font panel open, slider moved"); click(at(OPACITY)); check("opacity panel open"); click(at(SPEED)); check("speed panel open"); click(at(SPEED));
    RECT r0, r1; GetWindowRect(app, &r0); { int x = r0.left + 300, y = r0.bottom - 12; mouse(x, y, 0); mouse(x, y, MOUSEEVENTF_LEFTDOWN); for (int i = 1; i <= 10; i++) { mouse(x + i * 4, y + i * 12, 0); Sleep(20); } mouse(x + 40, y + 120, MOUSEEVENTF_LEFTUP); Sleep(200); } GetWindowRect(app, &r1); check("dragged"); out("| drag moved the window by %ld, %ld px | | | | | | | %s |\n", r1.left - r0.left, r1.top - r0.top, ok(std::abs(r1.left - r0.left - 40) < 3 && std::abs(r1.top - r0.top - 120) < 3));
    { int x = r1.right - 5, y = r1.bottom - 5; mouse(x, y, 0); mouse(x, y, MOUSEEVENTF_LEFTDOWN); for (int i = 1; i <= 6; i++) { mouse(x + i * 5, y + i * 10, 0); Sleep(20); } mouse(x + 30, y + 60, MOUSEEVENTF_LEFTUP); Sleep(200); GetWindowRect(app, &r0); check("resized"); out("| resize changed the size by %ld, %ld px | | | | | | | %s |\n", (r0.right - r0.left) - (r1.right - r1.left), (r0.bottom - r0.top) - (r1.bottom - r1.top), ok(r0.bottom - r0.top > r1.bottom - r1.top)); } click(at(SNAP)); check("parked under camera");
    bool routed = sh->clicks == clicks0 && sh->wheels == wheels0; out("| no click or wheel meant for the app reached the deck | | | | | | | %s |\n", ok(routed));
    click(at(LOCK)); check("locked (click-through)"); { GetWindowRect(app, &r0); POINT c{(r0.left + r0.right) / 2, (r0.top + r0.bottom) / 2}; LONG k = sh->clicks, w = sh->wheels; click(c); mouse(c.x, c.y, MOUSEEVENTF_WHEEL, (DWORD)-120); Sleep(150); out("| locked: click and wheel pass to the deck | | | | | | | %s |\n", ok(sh->clicks == k + 1 && sh->wheels == w + 1)); } keys({VK_CONTROL, VK_MENU, 'L'}); check("unlocked by shortcut");
    keys({VK_CONTROL, VK_MENU, 'H'}); check("hidden by shortcut"); keys({VK_CONTROL, VK_MENU, 'H'}); Sleep(300); check("shown again"); for (int i = 0; i < 6; i++) { keys({VK_CONTROL, VK_MENU, 'H'}); keys({VK_CONTROL, VK_MENU, 'L'}); } check("hide and lock toggled 6 times");
    script("script-test.md", 150); Sleep(1600); check("script file edited on disk"); out("| edited file reloaded by itself, %d of 150 words | | | | | | | %s |\n", words(), ok(words() == 150));
    { const wchar_t t[] = L"# Title\r\nfive words were pasted here [cue]"; HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sizeof t); memcpy(GlobalLock(g), t, sizeof t); GlobalUnlock(g); OpenClipboard(nullptr); EmptyClipboard(); SetClipboardData(CF_UNICODETEXT, g); CloseClipboard(); click(at(PASTE)); check("pasted from clipboard"); out("| paste button used the clipboard, %d of 5 words | | | | | | | %s |\n", words(), ok(words() == 5)); }
    keys({VK_CONTROL, VK_MENU, VK_SPACE}); bool pl = (state() & 16) != 0; keys({VK_CONTROL, VK_MENU, VK_SPACE}); out("| play and pause by shortcut | | | | | | | %s |\n", ok(pl && !(state() & 16)));
    Sleep(700); go = false; mon.join(); out("\nContinuous watch: %d full-screen frames grabbed while all of the above ran, %d contained any change. %s Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.\n\nDeck lost activation %ld times, received %ld of %d keystrokes. %s\n", polls.load(), leaks.load(), ok(polls > 50 && !leaks), sh->deact, sh->keys, sent, ok(!sh->deact && sh->keys >= sent));

    out("\n### Protection dropped on purpose\n\n"); int before = state() & 15; ULONGLONG t0 = GetTickCount64(), exposed = 0, concealedAt = 0, clean = 0; PostMessage(app, WM_APP + 3, 0, 0); while (GetTickCount64() < t0 + 5000) { int d = diff(gdi(), bg); ULONGLONG n = GetTickCount64() - t0; if (d && !exposed) exposed = n + 1; if (!concealedAt && (state() & 128)) concealedAt = n + 1; if (exposed && !d) { clean = n; break; } } Sleep(1800);
    out("Protection was removed while the app showed a script (own check said %d). Exposure first captured at %llu ms, capture clean again at %llu ms, app reports %d afterwards. %s\n", before, exposed, clean, state() & 15, ok(exposed && clean && clean < 3000 && (state() & 15) == 1 && diff(gdi(), bg) == 0)); 
    { FILETIME a, e, k0, u0, k1, u1; GetProcessTimes(pi.hProcess, &a, &e, &k0, &u0); Sleep(3000); GetProcessTimes(pi.hProcess, &a, &e, &k1, &u1); auto v = [](FILETIME f) { return ((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) / 1e4; }; out("\nIdle CPU: %.1f%% of one core on this virtual machine.\n", (v(k1) + v(u1) - v(k0) - v(u0)) / 30.0); }
    click(at(CLOSE)); bool gone = WaitForSingleObject(pi.hProcess, 4000) == WAIT_OBJECT_0; out("\nClose button ended the process. %s\n", ok(gone)); PostMessage(sh->h, WM_CLOSE, 0, 0); WaitForSingleObject(dk.hProcess, 2000); out("\n%s: %d failed checks.\n\nApp test finished.\n", fails ? "FAILED" : "PASSED", fails); fclose(rep); ExitProcess(fails ? 1 : 0);
}
