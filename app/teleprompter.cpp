// Teleprompter: a floating script window that the presenter can see and screen capture cannot.
//
// Rules this file keeps, each one taken from measurements in docs/measurements.md:
//   1. The app owns exactly one top-level window. Menus, tooltips, dialogs and combo lists start unprotected, so none are used.
//   2. Capture exclusion is set before the window is first shown.
//   3. The window is never hidden with SW_HIDE, because on build 20348 it comes back as a black box in captures.
//      "Hide" draws an empty, click-through window instead.
//   4. The window starts without WS_EX_LAYERED. Click-through adds it later, after exclusion is in place.
//   5. The flag is not trusted. The app looks for its own pixels in a real screen capture and blanks the script if it finds them.
#define NOMINMAX
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <oleauto.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include <dcomp.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
using Microsoft::WRL::ComPtr;
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

// ---------- state ----------
enum Id { NONE, RESET, FONT, OPACITY, SPEED, PLAY, PASTE, SNAP, LOCK, HIDE, CLOSE, SLIDER, ACK, DRAG, SIZE_R, SIZE_B, SIZE_RB, BODY,
    SLIDER2, LEFT_, CENTER_, RIGHT_, MIRROR, FLIP, VOICE, SLIDES, CDOWN, INK0, INK4 = INK0 + 4, PAPER0, PAPER3 = PAPER0 + 3 };
enum Shield { UNKNOWN, HIDDEN, VISIBLE };
struct Hit { Id id; D2D1_RECT_F r; };
struct Section { UINT32 pos; std::wstring name; };
struct Range { UINT32 pos, len; bool heading; };

static const float BAR = 48, FOOT = 30, ROW = 38, PAD = 28, MIN_W = 600, MIN_H = 260;
static const float TEXT_MIN = 20, TEXT_MAX = 120, WPM_MIN = 60, WPM_MAX = 240, MARGIN_MAX = 30, LENGTH_MAX = 90;
static const float ALPHA_MIN = 0.70f;    // white and amber text stay at 4.5:1 or better even over a pure white page
struct Tint { const wchar_t* name; float r, g, b; };
static const Tint INKS[5] = {{L"White", 1, 1, 1}, {L"Yellow", 1, .93f, .55f}, {L"Mint", .66f, .97f, .80f}, {L"Sky", .66f, .84f, 1}, {L"Pink", 1, .84f, .89f}};
static const Tint PAPERS[4] = {{L"Slate", .047f, .055f, .075f}, {L"Black", 0, 0, 0}, {L"Navy", .02f, .045f, .13f}, {L"Plum", .075f, .03f, .09f}};

static struct {
    HWND h; UINT dpi = 96; bool visibleMode = false, test = false;
    float size = 30, alpha = 0.82f, wpm = 130;
    std::wstring raw, text, path; FILETIME stamp{}; int words = 0;
    std::vector<Section> sections; std::vector<Range> ranges;
    float scroll = 0, target = 0, layoutH = 1; bool playing = false, started = false; double elapsed = 0;
    bool locked = false, hidden = false; Id panel = NONE, hover = NONE, press = NONE;
    Shield shield = UNKNOWN; int phase = 0, seen = 0, unseen = 0; bool flagOk = false;
    bool mirrored = false, remote = false, ack = false;
    std::wstring toast; ULONGLONG toastEnd = 0;
    std::vector<Hit> hits; POINT grab{}; RECT grabRect{}; bool dirty = true;
    D2D1_POINT_2F dot{};
    float margin = 0, length = 0, count = 0, pace = 1; int align = 0, inkId = 0, paperId = 0; bool mirror = false, flip = false, countdown = true;
    bool voice = false, slides = false; int slide = 0; std::wstring ownRaw, ownPath; bool holding = false;
    D2D1_RECT_F area{}; float textX = 0, textY = 0;
} A;


static ComPtr<ID3D11Device> d3d; static ComPtr<IDXGISwapChain1> chain; static ComPtr<ID2D1Factory1> d2f; static ComPtr<ID2D1Device> d2d; static ComPtr<ID2D1DeviceContext> dc;
static ComPtr<IDCompositionDevice> comp; static ComPtr<IDCompositionTarget> compTarget; static ComPtr<IDCompositionVisual> visual;
static ComPtr<IDWriteFactory> dw; static ComPtr<IDWriteTextFormat> fUi, fUiBold, fIcon, fTimer, fNotice, fBig; static ComPtr<IDWriteTextLayout> script; static ComPtr<ID2D1SolidColorBrush> br;
static std::wstring uiFont, iconFont;

static float W() { RECT r; GetClientRect(A.h, &r); return r.right * 96.f / A.dpi; }
static float H() { RECT r; GetClientRect(A.h, &r); return r.bottom * 96.f / A.dpi; }
static void toast(const std::wstring& t) { A.toast = t; A.toastEnd = GetTickCount64() + 2600; A.dirty = true; }
static bool concealed() { return !A.visibleMode && (!A.flagOk || A.shield == VISIBLE || ((A.mirrored || A.remote) && !A.ack)); }

// ---------- script ----------
static const wchar_t* SAMPLE =
L"# Welcome\nThis window is on your screen and nowhere else. Press play, or scroll with the wheel. Your slides keep the keyboard the whole time.\n\n"
L"# Load your script\nCopy your text anywhere, then press the paste button. You can also drop a text file here. If you edit that file, this window follows. [pause]\n\n"
L"# Keep your eyes up\nThe bright line sits near the top on purpose. Press the camera button to park the window under your webcam.\n\n"
L"# When you are ready\nLock the window and your clicks go straight through to whatever is behind it. Control, Alt and L unlocks it again.\n";

static void buildLayout() {
    if (!dw) return;
    float w = std::max(120.f, W() * (1 - 2 * A.margin / 100) - 2 * PAD - 8); float keep = A.layoutH > 1 ? A.scroll / A.layoutH : 0;
    ComPtr<IDWriteTextFormat> f; dw->CreateTextFormat(uiFont.c_str(), nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, A.size, L"", &f);
    f->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, A.size * 1.42f, A.size * 1.08f); f->SetTextAlignment(A.align == 1 ? DWRITE_TEXT_ALIGNMENT_CENTER : A.align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
    script.Reset(); dw->CreateTextLayout(A.text.c_str(), (UINT32)A.text.size(), f.Get(), w, 1e6f, &script); if (!script) return;
    for (auto& r : A.ranges) { DWRITE_TEXT_RANGE t{r.pos, r.len}; script->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD, t); script->SetFontSize(A.size * (r.heading ? 0.62f : 0.72f), t); }
    DWRITE_TEXT_METRICS m; script->GetMetrics(&m); A.layoutH = std::max(1.f, m.height); A.scroll = A.target = keep * A.layoutH; A.dirty = true;
}
static void setScript(const std::wstring& raw) {
    A.raw = raw; A.text.clear(); A.sections.clear(); A.ranges.clear(); A.words = 0; size_t i = 0;
    while (i <= raw.size()) {
        size_t e = raw.find(L'\n', i); if (e == std::wstring::npos) e = raw.size(); std::wstring line = raw.substr(i, e - i); i = e + 1;
        while (!line.empty() && (line.back() == L'\r' || line.back() == L' ')) line.pop_back();
        UINT32 at = (UINT32)A.text.size();
        if (!line.empty() && line[0] == L'#') {
            size_t k = line.find_first_not_of(L"# "); line = k == std::wstring::npos ? L"" : line.substr(k);
            A.sections.push_back({at, line}); A.ranges.push_back({at, (UINT32)line.size(), true});
        } else {
            bool in = false, cue = false; size_t cs = 0;
            for (size_t c = 0; c < line.size(); c++) {
                if (line[c] == L'[') { cue = true; cs = c; } if (line[c] == L']' && cue) { cue = false; A.ranges.push_back({at + (UINT32)cs, (UINT32)(c - cs + 1), false}); in = false; continue; }
                bool sp = iswspace(line[c]) != 0; if (!sp && !in && !cue) A.words++; in = !sp;
            }
        }
        A.text += line; if (i <= raw.size()) A.text += L'\n';
    }
    A.scroll = A.target = 0; A.layoutH = 1; A.playing = false; buildLayout();
}
static std::wstring dataDir() { wchar_t p[MAX_PATH]; if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, p))) return L"."; std::wstring d = std::wstring(p) + L"\\Teleprompter"; CreateDirectoryW(d.c_str(), nullptr); return d; }
static bool readFile(const std::wstring& p, std::wstring& out, FILETIME* ft) {
    HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz; GetFileSizeEx(f, &sz); if (sz.QuadPart > 4 << 20) { CloseHandle(f); return false; }
    std::string b((size_t)sz.QuadPart, 0); DWORD n = 0; BOOL ok = ReadFile(f, &b[0], (DWORD)b.size(), &n, nullptr); if (ft) GetFileTime(f, nullptr, nullptr, ft); CloseHandle(f); if (!ok) return false; b.resize(n);
    if (n >= 2 && (BYTE)b[0] == 0xFF && (BYTE)b[1] == 0xFE) { out.assign((const wchar_t*)(b.data() + 2), (n - 2) / 2); return true; }
    size_t o = n >= 3 && (BYTE)b[0] == 0xEF && (BYTE)b[1] == 0xBB && (BYTE)b[2] == 0xBF ? 3 : 0; UINT cp = CP_UTF8;
    int k = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, b.data() + o, (int)(n - o), nullptr, 0); if (!k && n > o) { cp = CP_ACP; k = MultiByteToWideChar(cp, 0, b.data() + o, (int)(n - o), nullptr, 0); }
    out.resize(k); if (k) MultiByteToWideChar(cp, 0, b.data() + o, (int)(n - o), &out[0], k); return true;
}
static void writeFile(const std::wstring& p, const std::wstring& t) {
    int k = WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), nullptr, 0, nullptr, nullptr); std::string b(k, 0); if (k) WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), &b[0], k, nullptr, nullptr);
    HANDLE f = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return; DWORD n; WriteFile(f, b.data(), (DWORD)b.size(), &n, nullptr); CloseHandle(f);
}
static void leaveSlides(bool restore); static float posY(UINT32 pos);
static bool openPath(const std::wstring& p, bool reload = false) {
    std::wstring t; FILETIME ft{}; if (!readFile(p, t, &ft)) { if (!reload) toast(L"That file could not be read"); return false; }
    leaveSlides(false);
    float keep = reload && A.layoutH > 1 ? A.scroll / A.layoutH : 0; setScript(t); A.scroll = A.target = keep * A.layoutH; A.path = p; A.stamp = ft; toast(reload ? L"Script updated from file" : L"Script loaded"); return true;
}
static std::atomic<bool> pasting{false};
static void paste() {      // another program can hold the clipboard for seconds, so it is read on a worker thread
    if (pasting.exchange(true)) return; toast(L"Reading the clipboard");
    std::thread([](HWND h) {
        auto t = new std::wstring; bool open = false; for (int i = 0; i < 20 && !(open = OpenClipboard(nullptr) != 0); i++) Sleep(50);
        if (open) { if (HANDLE m = GetClipboardData(CF_UNICODETEXT)) if (auto* p = (const wchar_t*)GlobalLock(m)) { *t = p; GlobalUnlock(m); } CloseClipboard(); }
        pasting = false; if (!PostMessageW(h, WM_APP + 12, open, (LPARAM)t)) delete t;
    }, A.h).detach();
}
static void onPaste(bool open, std::wstring* p) {
    std::wstring t = std::move(*p); delete p; if (!open) return toast(L"The clipboard is busy, try again");
    if (t.find_first_not_of(L" \r\n\t") == std::wstring::npos) return toast(L"Copy some text first, then press paste");
    leaveSlides(false); A.path.clear(); setScript(t); writeFile(dataDir() + L"\\script.txt", A.raw); wchar_t b[64]; swprintf(b, 64, L"Pasted %d words", A.words); toast(b);
}

// ---------- settings ----------
static void save() {
    std::wstring f = dataDir() + L"\\settings.ini"; RECT r; GetWindowRect(A.h, &r); wchar_t b[128];
    auto put = [&](const wchar_t* k, const wchar_t* v) { WritePrivateProfileStringW(L"hud", k, v, f.c_str()); };
    swprintf(b, 128, L"%ld %ld %ld %ld", r.left, r.top, r.right - r.left, r.bottom - r.top); put(L"rect", b);
    swprintf(b, 128, L"%d", (int)A.size); put(L"size", b); swprintf(b, 128, L"%d", (int)std::lround(A.alpha * 100)); put(L"opacity", b); swprintf(b, 128, L"%d", (int)A.wpm); put(L"wpm", b);
    const struct { const wchar_t* k; int v; } more[] = {{L"margin", (int)A.margin}, {L"length", (int)A.length}, {L"align", A.align}, {L"ink", A.inkId}, {L"paper", A.paperId}, {L"mirror", A.mirror}, {L"flip", A.flip}, {L"countdown", A.countdown}};
    for (auto& m : more) { swprintf(b, 128, L"%d", m.v); put(m.k, b); }
    put(L"file", (A.slides ? A.ownPath : A.path).c_str()); writeFile(dataDir() + L"\\script.txt", A.slides ? A.ownRaw : A.raw);
}

// ---------- capture protection ----------
static void protect() {
    if (A.visibleMode) { SetWindowDisplayAffinity(A.h, WDA_NONE); A.flagOk = false; return; }
    DWORD a = 0; SetWindowDisplayAffinity(A.h, WDA_EXCLUDEFROMCAPTURE); A.flagOk = GetWindowDisplayAffinity(A.h, &a) && a == WDA_EXCLUDEFROMCAPTURE;
}
static const D2D1_COLOR_F DOTS[3][2] = {{{.60f, .64f, .70f, 1}, {.52f, .56f, .62f, 1}}, {{.24f, .86f, .60f, 1}, {.20f, .76f, .52f, 1}}, {{1, .36f, .34f, 1}, {.88f, .28f, .26f, 1}}};
static void checkCapture() {
    // The status dot alternates between two shades. Seeing the current shade in a screen capture twice running means this window is being captured.
    if (!A.hidden) {
        POINT p{(LONG)std::lround(A.dot.x * A.dpi / 96), (LONG)std::lround(A.dot.y * A.dpi / 96)}; ClientToScreen(A.h, &p);
        HDC s = GetDC(nullptr), m = CreateCompatibleDC(s); HBITMAP b = CreateCompatibleBitmap(s, 1, 1); auto o = SelectObject(m, b); BOOL ok = BitBlt(m, 0, 0, 1, 1, s, p.x, p.y, SRCCOPY); COLORREF c = ok ? GetPixel(m, 0, 0) : CLR_INVALID;
        SelectObject(m, o); DeleteObject(b); DeleteDC(m); ReleaseDC(nullptr, s);
        if (c != CLR_INVALID) {
            auto& d = DOTS[A.shield][A.phase]; auto near8 = [](float f, int v) { return std::abs((int)std::lround(f * 255) - v) <= 7; }; bool match = near8(d.r, GetRValue(c)) && near8(d.g, GetGValue(c)) && near8(d.b, GetBValue(c));
            if (match) { A.seen++; A.unseen = 0; } else { A.unseen++; A.seen = 0; }
            Shield was = A.shield; if (A.seen >= 2) A.shield = VISIBLE; else if (A.unseen >= 2) A.shield = HIDDEN;
            if (was != A.shield) { A.seen = A.unseen = 0; if (A.shield == VISIBLE && !A.visibleMode) { protect(); A.playing = false; } }
        }
    }
    A.phase ^= 1; A.dirty = true;
}
static void checkDisplays() {
    UINT32 np = 0, nm = 0; bool mir = false;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) == ERROR_SUCCESS && np) {
        std::vector<DISPLAYCONFIG_PATH_INFO> p(np); std::vector<DISPLAYCONFIG_MODE_INFO> m(nm);
        if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, p.data(), &nm, m.data(), nullptr) == ERROR_SUCCESS)
            for (UINT32 i = 0; i < np; i++) for (UINT32 j = i + 1; j < np; j++) { auto &a = p[i].sourceInfo, &b = p[j].sourceInfo; if (a.id == b.id && a.adapterId.LowPart == b.adapterId.LowPart && a.adapterId.HighPart == b.adapterId.HighPart) mir = true; }
    }
    bool rem = GetSystemMetrics(SM_REMOTESESSION) != 0; if (mir != A.mirrored || rem != A.remote) { A.mirrored = mir; A.remote = rem; A.ack = false; A.dirty = true; }
}

// ---------- voice pacing ----------
// The microphone is read only while this is on. Each block is reduced to one loudness number and dropped: nothing is stored or sent.
struct VoiceGate {      // speech is louder than the room by a margin; the room level is learned from the quiet moments
    float floor = -50; ULONGLONG last = 0;
    bool feed(float db, ULONGLONG now) { floor += (db - floor) * (db < floor ? .2f : .002f); floor = std::clamp(floor, -80.f, -30.f); if (db > floor + 10 && db > -55) last = now; return last && now - last < 700; }
};
static std::atomic<bool> speaking{false}; static std::atomic<int> micRun{0}; static VoiceGate testGate;
static void micThread(int run, HWND h) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); { ComPtr<IMMDeviceEnumerator> en; ComPtr<IMMDevice> dev; ComPtr<IAudioClient> ac; ComPtr<IAudioCaptureClient> cc; WAVEFORMATEX* wf = nullptr; VoiceGate gate; HRESULT hr;
    if (SUCCEEDED(hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en))) && SUCCEEDED(hr = en->GetDefaultAudioEndpoint(eCapture, eCommunications, &dev)) && SUCCEEDED(hr = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)ac.GetAddressOf()))
        && SUCCEEDED(hr = ac->GetMixFormat(&wf)) && SUCCEEDED(hr = ac->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 2000000, 0, wf, nullptr)) && SUCCEEDED(hr = ac->GetService(__uuidof(IAudioCaptureClient), (void**)cc.GetAddressOf()))) hr = ac->Start();
    bool isFloat = wf && (wf->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (wf->wFormatTag == WAVE_FORMAT_EXTENSIBLE && ((WAVEFORMATEXTENSIBLE*)wf)->SubFormat.Data1 == WAVE_FORMAT_IEEE_FLOAT));
    if (SUCCEEDED(hr) && !(isFloat && wf->wBitsPerSample == 32) && wf->wBitsPerSample != 16) hr = E_NOTIMPL;
    double sum = 0; UINT64 n = 0; const UINT block = wf ? wf->nSamplesPerSec / 50 : 960;
    while (SUCCEEDED(hr) && micRun == run) {
        UINT32 packet = 0; if (FAILED(hr = cc->GetNextPacketSize(&packet))) break;
        if (!packet) { Sleep(10); if (gate.last && GetTickCount64() - gate.last >= 700) speaking = false; continue; }
        BYTE* d; UINT32 frames; DWORD fl; if (FAILED(hr = cc->GetBuffer(&d, &frames, &fl, nullptr, nullptr))) break;
        for (UINT32 i = 0; i < frames; i++) { double v = fl & AUDCLNT_BUFFERFLAGS_SILENT ? 0 : isFloat ? ((float*)d)[i * wf->nChannels] : ((short*)d)[i * wf->nChannels] / 32768.0; sum += v * v; if (++n >= block) { speaking = gate.feed((float)(10 * std::log10(sum / n + 1e-10)), GetTickCount64()); sum = 0; n = 0; } }
        cc->ReleaseBuffer(frames);
    }
    if (ac) ac->Stop(); if (wf) CoTaskMemFree(wf); if (FAILED(hr) && micRun == run) PostMessageW(h, WM_APP + 11, run, hr); }
    CoUninitialize();
}
static void setVoice(bool on) { A.voice = on; speaking = false; int run = ++micRun; if (on && !(A.test && GetEnvironmentVariableW(L"TELEPROMPTER_NOMIC", nullptr, 0))) std::thread(micThread, run, A.h).detach(); toast(on ? L"The script moves only while you speak" : L"Steady scrolling"); }

// ---------- PowerPoint notes ----------
// PowerPoint is only read, and only on a worker thread, so a busy PowerPoint can never freeze the script.
struct Var : VARIANT { Var() { VariantInit(this); } ~Var() { VariantClear(this); } Var(const Var&) = delete; void operator=(const Var&) = delete; };
static HRESULT ask(IDispatch* o, const wchar_t* name, VARIANT* out, int index = 0) {
    if (!o) return E_POINTER; LPOLESTR n = const_cast<LPOLESTR>(name); DISPID id; HRESULT hr; for (int i = 0; ((hr = o->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, &id)) == RPC_E_CALL_REJECTED || hr == RPC_E_SERVERCALL_RETRYLATER) && i < 40; i++) Sleep(50); if (FAILED(hr)) return hr;
    VARIANT a; VariantInit(&a); a.vt = VT_I4; a.lVal = index; DISPPARAMS p{index ? &a : nullptr, nullptr, index ? 1u : 0u, 0}; 
    for (int i = 0;; i++) { hr = o->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET | DISPATCH_METHOD, &p, out, nullptr, nullptr); if ((hr != RPC_E_CALL_REJECTED && hr != RPC_E_SERVERCALL_RETRYLATER) || i == 40) return hr; Sleep(50); }      // PowerPoint refuses calls while it is busy
}
static ComPtr<IDispatch> node(IDispatch* o, const wchar_t* name, int index = 0) { Var v; ComPtr<IDispatch> r; if (SUCCEEDED(ask(o, name, &v, index)) && v.vt == VT_DISPATCH) r = v.pdispVal; return r; }
static int number(IDispatch* o, const wchar_t* name) { Var v, n; return SUCCEEDED(ask(o, name, &v)) && SUCCEEDED(VariantChangeType(&n, &v, 0, VT_I4)) ? n.lVal : 0; }
static std::wstring words(IDispatch* o, const wchar_t* name) { Var v; return SUCCEEDED(ask(o, name, &v)) && v.vt == VT_BSTR && v.bstrVal ? std::wstring(v.bstrVal, SysStringLen(v.bstrVal)) : L""; }
static std::wstring shapeText(IDispatch* shape) { return words(node(node(shape, L"TextFrame").Get(), L"TextRange").Get(), L"Text"); }
static std::wstring slideNotes(IDispatch* slide) {
    auto ph = node(node(node(slide, L"NotesPage").Get(), L"Shapes").Get(), L"Placeholders"); int n = number(ph.Get(), L"Count"); std::wstring t;
    for (int i = 1; i <= n; i++) { auto s = node(ph.Get(), L"Item", i); if (number(node(s.Get(), L"PlaceholderFormat").Get(), L"Type") == 2) t = shapeText(s.Get()); }      // 2 is ppPlaceholderBody
    return t;
}
static std::wstring slideTitle(IDispatch* slide) { auto sh = node(slide, L"Shapes"); std::wstring t = number(sh.Get(), L"HasTitle") ? shapeText(node(sh.Get(), L"Title").Get()) : L""; for (auto& c : t) if (c < 32) c = L' '; return t; }
static std::wstring asScript(int i, const std::wstring& title, std::wstring notes) {
    std::wstring t = L"# " + std::to_wstring(i) + (title.empty() ? L"" : L"   " + title) + L"\n", line; for (auto& c : notes) if (c == L'\r' || c == L'\v') c = L'\n';
    if (notes.find_first_not_of(L" \n\t") == std::wstring::npos) return t + L"[no notes on this slide]\n\n";
    size_t a = 0; while (a <= notes.size()) { size_t e = notes.find(L'\n', a); if (e == std::wstring::npos) e = notes.size(); if (notes[a] == L'#') t += L' '; t += notes.substr(a, e - a) + L"\n"; a = e + 1; } return t + L"\n";      // a leading # would read as a new slide
}
static ComPtr<IDispatch> powerPoint() {
    CLSID id; ComPtr<IUnknown> u; ComPtr<IDispatch> app; if (SUCCEEDED(CLSIDFromProgID(L"PowerPoint.Application", &id)) && SUCCEEDED(GetActiveObject(id, nullptr, &u))) u.As(&app); if (app) return app;
    // Office lists itself as running only after it first loses focus, and this window never takes focus. So ask PowerPoint's own window directly.
    static auto from = (HRESULT(WINAPI*)(HWND, DWORD, REFIID, void**))(void*)GetProcAddress(LoadLibraryExW(L"oleacc.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), "AccessibleObjectFromWindow"); if (!from) return app;
    for (const wchar_t* top : {L"screenClass", L"PPTFrameClass"}) for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, top, nullptr)) != nullptr && !app;) {
        std::vector<HWND> kids; EnumChildWindows(w, [](HWND c, LPARAM l) -> BOOL { wchar_t n[32]; GetClassNameW(c, n, 32); if (!wcscmp(n, L"paneClassDC")) ((std::vector<HWND>*)l)->push_back(c); return TRUE; }, (LPARAM)&kids);
        for (HWND c : kids) { ComPtr<IDispatch> view; if (SUCCEEDED(from(c, (DWORD)OBJID_NATIVEOM, IID_IDispatch, (void**)view.GetAddressOf())) && (app = node(view.Get(), L"Application"))) break; }
    }
    return app;
}
struct Deck { int run = 0, slide = 0; bool found = false, fresh = false; std::wstring script; };
static std::atomic<int> deckRun{0};
static void deckThread(int run, HWND h) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); { std::wstring key, current; int last = -1;
    while (deckRun == run) {
        auto d = new Deck; d->run = run; if (auto app = powerPoint()) {
            ComPtr<IDispatch> view, pres; auto shows = node(app.Get(), L"SlideShowWindows"); if (number(shows.Get(), L"Count")) { auto win = node(shows.Get(), L"Item", 1); view = node(win.Get(), L"View"); pres = node(win.Get(), L"Presentation"); } else { view = node(node(app.Get(), L"ActiveWindow").Get(), L"View"); pres = node(app.Get(), L"ActivePresentation"); }
            auto slide = node(view.Get(), L"Slide"); d->slide = number(slide.Get(), L"SlideIndex"); auto all = node(pres.Get(), L"Slides"); int n = number(all.Get(), L"Count"); d->found = n > 0;
            if (n && d->slide) { std::wstring k = words(pres.Get(), L"FullName") + L"|" + std::to_wstring(n), now = slideNotes(slide.Get());
                if (k != key || (d->slide == last && now != current)) { for (int i = 1; i <= n && deckRun == run; i++) { auto s = node(all.Get(), L"Item", i); d->script += asScript(i, slideTitle(s.Get()), slideNotes(s.Get())); } d->fresh = true; key = k; }
                last = d->slide; current = now; }
        }
        if (deckRun != run || !PostMessageW(h, WM_APP + 10, 0, (LPARAM)d)) delete d;
        for (int i = 0; i < 5 && deckRun == run; i++) Sleep(50);
    } }
    CoUninitialize();
}
static void onDeck(Deck* d) {
    if (d->run != deckRun || !A.slides) { delete d; return; }
    if (d->fresh) { bool was = A.playing; float keep = A.scroll; setScript(d->script); A.playing = was; A.scroll = A.target = std::min(keep, A.layoutH); A.slide = 0; }
    if (d->slide && d->slide <= (int)A.sections.size() && d->slide != A.slide) { A.slide = d->slide; A.target = posY(A.sections[d->slide - 1].pos); }
    if (!d->found && A.slide == 0 && A.toastEnd < GetTickCount64()) toast(L"Open your deck in PowerPoint to load its notes"); A.dirty = true; delete d;
}
static void leaveSlides(bool restore) { if (!A.slides) return; ++deckRun; A.slides = false; A.slide = 0; if (restore) { A.path = A.ownPath; setScript(A.ownRaw); } }
static void setSlides(bool on) { if (!on) { leaveSlides(true); toast(L"Back to your own script"); return; } A.ownRaw = A.raw; A.ownPath = A.path; A.path.clear(); A.slides = true; A.slide = 0; std::thread(deckThread, ++deckRun, A.h).detach(); toast(L"Looking for PowerPoint"); }
static float slideEnd() { return A.slides && A.slide && A.slide < (int)A.sections.size() ? std::max(posY(A.sections[A.slide - 1].pos), posY(A.sections[A.slide].pos) - A.size * 2.2f) : A.layoutH; }

// ---------- modes ----------
static void clickThrough(bool on) {
    LONG_PTR ex = GetWindowLongPtrW(A.h, GWL_EXSTYLE); const LONG_PTR bits = WS_EX_LAYERED | WS_EX_TRANSPARENT;
    SetWindowLongPtrW(A.h, GWL_EXSTYLE, on ? ex | bits : ex & ~bits); if (on) SetLayeredWindowAttributes(A.h, 0, 255, LWA_ALPHA);
    DWORD a = 0; if (!A.visibleMode && (!GetWindowDisplayAffinity(A.h, &a) || a != WDA_EXCLUDEFROMCAPTURE)) protect();
}
static void setLock(bool on) { A.locked = on; A.panel = A.hover = A.press = NONE; clickThrough(on || A.hidden); if (!on) toast(L"Unlocked"); A.dirty = true; }
static void setHidden(bool on) { A.hidden = on; A.panel = A.hover = A.press = NONE; clickThrough(on || A.locked); A.seen = A.unseen = 0; A.dirty = true; }
static void reset() { A.scroll = A.target = 0; A.elapsed = A.count = 0; A.playing = A.started = false; toast(L"Back to the start, timer cleared"); }
static void play() { if (concealed()) return; if (!A.playing && A.target >= A.layoutH - 1) { A.scroll = A.target = 0; } A.playing = !A.playing; A.count = A.playing && A.countdown && A.elapsed == 0 ? 3.f : 0; A.pace = A.voice && !speaking ? 0.f : 1.f; A.started = true; A.dirty = true; }
static void scrollBy(float d) { A.target = std::clamp(A.target + d, 0.f, A.layoutH); A.dirty = true; }
static float posY(UINT32 pos) { if (!script) return 0; FLOAT x, y; DWRITE_HIT_TEST_METRICS m; script->HitTestTextPosition(pos, FALSE, &x, &y, &m); return y; }
static void jump(int dir) {
    if (A.sections.empty()) return; float best = dir > 0 ? A.layoutH : 0; 
    for (auto& s : A.sections) { float y = posY(s.pos); if (dir > 0 && y > A.target + 2) { best = y; break; } if (dir < 0 && y < A.target - 2) best = y; } A.target = best; A.dirty = true;
}
static void snap() {
    MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromWindow(A.h, MONITOR_DEFAULTTONEAREST), &mi); RECT r; GetWindowRect(A.h, &r); int w = r.right - r.left;
    SetWindowPos(A.h, HWND_TOPMOST, (mi.rcMonitor.left + mi.rcMonitor.right - w) / 2, mi.rcMonitor.top + MulDiv(4, A.dpi, 96), 0, 0, SWP_NOSIZE | SWP_NOACTIVATE); toast(L"Parked under the camera");
}
struct Slide { const wchar_t* name; float* v; float lo, hi; };
static Slide sliderAt(int row) {      // each panel has one or two sliders, then a row of buttons
    if (A.panel == FONT) return row ? Slide{L"Margins", &A.margin, 0, MARGIN_MAX} : Slide{L"Text size", &A.size, TEXT_MIN, TEXT_MAX};
    if (A.panel == OPACITY && !row) return {L"Background", &A.alpha, ALPHA_MIN, 1};
    if (A.panel == SPEED) return row ? Slide{L"Talk length", &A.length, 0, LENGTH_MAX} : Slide{L"Speed", &A.wpm, WPM_MIN, WPM_MAX};
    return {nullptr, nullptr, 0, 1};
}
static int panelRows() { return A.panel == NONE ? 0 : A.panel == OPACITY ? 2 : 3; }
static D2D1_RECT_F track(int row) { float cy = BAR + 4 + ROW * row + ROW / 2; return D2D1::RectF(PAD + 108, cy - 2, W() - PAD - 84, cy + 2); }
static void fitLength() {
    if (A.length < 1 || !A.words) return; float need = A.words / A.length; A.wpm = std::clamp(std::round(need), WPM_MIN, WPM_MAX); wchar_t b[96];
    if (need > WPM_MAX) swprintf(b, 96, L"Too long: %d words need %d a minute", A.words, (int)need); else if (need < WPM_MIN) swprintf(b, 96, L"The script is short for %d minutes", (int)A.length); else swprintf(b, 96, L"Speed set to %d words a minute to fit %d min", (int)A.wpm, (int)A.length); toast(b);
}
static void slideTo(int row, float x) { Slide s = sliderAt(row); if (!s.v) return; auto t = track(row); float f = std::clamp((x - t.left) / (t.right - t.left), 0.f, 1.f); *s.v = s.lo + f * (s.hi - s.lo); if (s.v != &A.alpha) *s.v = std::round(*s.v); if (A.panel == FONT) buildLayout(); if (s.v == &A.length) fitLength(); A.dirty = true; }
static void nudgeSize(float d) { A.size = std::clamp(A.size + d, TEXT_MIN, TEXT_MAX); buildLayout(); wchar_t b[32]; swprintf(b, 32, L"Text size %d", (int)A.size); toast(b); }
static void act(Id id) {
    switch (id) {
    case RESET: reset(); break; case PLAY: play(); break; case PASTE: paste(); break; case SNAP: snap(); break; case LOCK: setLock(true); break; case HIDE: setHidden(true); break;
    case CLOSE: DestroyWindow(A.h); break; case ACK: A.ack = true; break; case FONT: case OPACITY: case SPEED: A.panel = A.panel == id ? NONE : id; break;
    case LEFT_: case CENTER_: case RIGHT_: A.align = id - LEFT_; buildLayout(); break; case MIRROR: A.mirror = !A.mirror; break; case FLIP: A.flip = !A.flip; break;
    case VOICE: setVoice(!A.voice); break; case SLIDES: setSlides(!A.slides); break; case CDOWN: A.countdown = !A.countdown; break; default: break;
    }
    if (id >= INK0 && id <= INK4) A.inkId = id - INK0; if (id >= PAPER0 && id <= PAPER3) A.paperId = id - PAPER0; if (id >= LEFT_) save();
    A.dirty = true;
}
static void goTo(float x, float y) {      // continue from the clicked line
    if (concealed() || !script) return; if (A.mirror) x = W() - x; if (A.flip) y = A.area.top + A.area.bottom - y; BOOL in, tr; DWRITE_HIT_TEST_METRICS m; if (SUCCEEDED(script->HitTestPoint(x - A.textX, y - A.textY + A.scroll, &tr, &in, &m))) { A.target = std::clamp(m.top, 0.f, A.layoutH); A.dirty = true; }
}
static void rescue() {      // a monitor that was unplugged must not take the window with it
    RECT r; GetWindowRect(A.h, &r); POINT c{(r.left + r.right) / 2, r.top + 20}; if (MonitorFromPoint(c, MONITOR_DEFAULTTONULL)) return; snap(); toast(L"Moved back onto this display");
}
static const wchar_t* hintFor(Id id) {
    switch (id) {
    case RESET: return L"Back to the start and clear the timer   Ctrl+Alt+R"; case FONT: return L"Size, margins and alignment"; case OPACITY: return L"Colours, background, mirror and flip"; case SPEED: return L"Speed, talk length, voice and PowerPoint";
    case MIRROR: return L"Left to right, for a glass teleprompter"; case FLIP: return L"Upside down, for a glass teleprompter"; case VOICE: return L"Scroll only while you speak. Audio is never stored"; case SLIDES: return L"Show the notes of the slide you are on"; case CDOWN: return L"Count 3, 2, 1 before the script starts";
    case PLAY: return L"Play or pause   Ctrl+Alt+Space"; case BODY: return A.playing ? nullptr : L"Click a line to continue from there"; case PASTE: return L"Use the copied text as the script"; case SNAP: return L"Park under the camera   Ctrl+Alt+C"; case LOCK: return L"Let clicks pass through   Ctrl+Alt+L";
    case HIDE: return L"Hide or show this window   Ctrl+Alt+H"; case CLOSE: return L"Close the teleprompter"; default: return id >= INK0 && id <= INK4 ? INKS[id - INK0].name : id >= PAPER0 && id <= PAPER3 ? PAPERS[id - PAPER0].name : nullptr;
    }
}

// ---------- drawing ----------
static bool hasFont(const wchar_t* n) { ComPtr<IDWriteFontCollection> c; dw->GetSystemFontCollection(&c); UINT32 i; BOOL e = FALSE; c->FindFamilyName(n, &i, &e); return e; }
static bool initGraphics() {
    UINT fl = D3D11_CREATE_DEVICE_BGRA_SUPPORT; if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, fl, nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr)) && FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, fl, nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr))) return false;
    ComPtr<IDXGIDevice> xd; d3d.As(&xd); ComPtr<IDXGIAdapter> ad; xd->GetAdapter(&ad); ComPtr<IDXGIFactory2> xf; ad->GetParent(IID_PPV_ARGS(&xf)); RECT r; GetClientRect(A.h, &r);
    DXGI_SWAP_CHAIN_DESC1 d{}; d.Width = r.right; d.Height = r.bottom; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    if (FAILED(xf->CreateSwapChainForComposition(d3d.Get(), &d, nullptr, &chain))) return false;
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), nullptr, (void**)d2f.ReleaseAndGetAddressOf()))) return false;
    d2f->CreateDevice(xd.Get(), &d2d); d2d->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc); dc->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &br);
    if (FAILED(DCompositionCreateDevice(xd.Get(), __uuidof(IDCompositionDevice), (void**)comp.ReleaseAndGetAddressOf()))) return false;
    comp->CreateTargetForHwnd(A.h, TRUE, &compTarget); comp->CreateVisual(&visual); visual->SetContent(chain.Get()); compTarget->SetRoot(visual.Get()); comp->Commit();
    if (!dw) DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)dw.ReleaseAndGetAddressOf());
    uiFont = hasFont(L"Segoe UI Variable Text") ? L"Segoe UI Variable Text" : L"Segoe UI"; iconFont = hasFont(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
    auto mk = [&](ComPtr<IDWriteTextFormat>& f, const std::wstring& fam, float sz, DWRITE_FONT_WEIGHT w, DWRITE_TEXT_ALIGNMENT al) { dw->CreateTextFormat(fam.c_str(), nullptr, w, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, sz, L"", &f); f->SetTextAlignment(al); f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); };
    mk(fUi, uiFont, 13, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_LEADING); mk(fUiBold, uiFont, 13, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); mk(fIcon, iconFont, 15, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
    mk(fBig, uiFont, 32, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); mk(fTimer, uiFont, 17, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); mk(fNotice, uiFont, 17, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); fNotice->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP); return true;
}
static ID2D1SolidColorBrush* ink(float r, float g, float b, float a = 1) { br->SetColor(D2D1::ColorF(r, g, b, a)); return br.Get(); }
static ID2D1SolidColorBrush* white(float a) { return ink(1, 1, 1, a); }
static void label(const std::wstring& t, IDWriteTextFormat* f, D2D1_RECT_F r, ID2D1Brush* b) { dc->DrawText(t.c_str(), (UINT32)t.size(), f, r, b, D2D1_DRAW_TEXT_OPTIONS_CLIP); }
static void button(Id id, const std::wstring& t, bool icon, float x, float w, bool on = false, D2D1_COLOR_F c = {1, 1, 1, .92f}) {
    auto r = D2D1::RectF(x, 8, x + w, BAR - 8); A.hits.push_back({id, r}); float bg = A.press == id ? .22f : A.hover == id ? .14f : on ? .10f : 0;
    if (bg > 0) dc->FillRoundedRectangle(D2D1::RoundedRect(r, 8, 8), white(bg)); br->SetColor(c); label(t, icon ? fIcon.Get() : fUiBold.Get(), r, br.Get());
}
static float chip(Id id, const wchar_t* t, float x, float cy, float w, bool on) {
    auto r = D2D1::RectF(x, cy - 14, x + w, cy + 14); A.hits.push_back({id, r}); auto rr = D2D1::RoundedRect(r, 14, 14); if (on) dc->FillRoundedRectangle(rr, ink(1, .78f, .38f)); else { dc->FillRoundedRectangle(rr, white(A.press == id ? .24f : A.hover == id ? .18f : .10f)); }
    label(t, fUiBold.Get(), r, on ? ink(.08f, .07f, .05f) : white(.95f)); return x + w + 8;
}
static float swatch(int id, const Tint& c, float x, float cy, bool on) {
    auto p = D2D1::Point2F(x + 11, cy); A.hits.push_back({(Id)id, D2D1::RectF(x - 2, cy - 14, x + 24, cy + 14)}); dc->FillEllipse(D2D1::Ellipse(p, 8, 8), ink(c.r, c.g, c.b)); dc->DrawEllipse(D2D1::Ellipse(p, 8, 8), white(.45f), 1); if (on || A.hover == id) dc->DrawEllipse(D2D1::Ellipse(p, 11, 11), white(on ? 1.f : .5f), 1.5f); return x + 27;
}
static std::wstring clock(double s) { wchar_t b[24]; int t = (int)s; if (t >= 3600) swprintf(b, 24, L"%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60); else swprintf(b, 24, L"%02d:%02d", t / 60, t % 60); return b; }
static void draw() {
    ComPtr<IDXGISurface> s; if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&s)))) return; ComPtr<ID2D1Bitmap1> bm; auto bp = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), (float)A.dpi, (float)A.dpi);
    if (FAILED(dc->CreateBitmapFromDxgiSurface(s.Get(), &bp, &bm))) return; dc->SetTarget(bm.Get()); dc->SetDpi((float)A.dpi, (float)A.dpi); dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); dc->BeginDraw(); dc->Clear(D2D1::ColorF(0, 0, 0, 0)); A.hits.clear();
    if (!A.hidden) {
        float w = W(), h = H(); bool bar = !A.locked; auto full = D2D1::RoundedRect(D2D1::RectF(.5f, .5f, w - .5f, h - .5f), 16, 16);
        dc->FillRoundedRectangle(full, ink(PAPERS[A.paperId].r, PAPERS[A.paperId].g, PAPERS[A.paperId].b, A.alpha)); dc->DrawRoundedRectangle(full, white(.16f), 1);
        // status dot, always opaque because the capture check samples it
        A.dot = D2D1::Point2F(26, bar ? BAR / 2 : h - FOOT / 2 - 2); br->SetColor(DOTS[A.shield][A.phase]); dc->FillEllipse(D2D1::Ellipse(A.dot, 5, 5), br.Get());
        if (bar) {
            float x = 42; button(RESET, L"Reset", false, x, 54); x += 56; button(FONT, L"Text", false, x, 48, A.panel == FONT); x += 50; button(OPACITY, L"Look", false, x, 50, A.panel == OPACITY); x += 52; button(SPEED, L"Pace", false, x, 50, A.panel == SPEED); x += 52;
            float rx = w - 12 - 5 * 36, cx = (x + rx) / 2 - 62; auto pr = D2D1::RectF(cx, 8, cx + 40, BAR - 8); A.hits.push_back({PLAY, pr});
            dc->FillRoundedRectangle(D2D1::RoundedRect(pr, 16, 16), A.press == PLAY ? ink(.98f, .72f, .30f) : A.hover == PLAY ? ink(1, .84f, .52f) : ink(1, .78f, .38f)); label(A.playing ? L"\uE769" : L"\uE768", fIcon.Get(), pr, ink(.08f, .07f, .05f));
            label(clock(A.elapsed), fTimer.Get(), D2D1::RectF(cx + 46, 8, cx + 124, BAR - 8), A.length >= 1 && A.elapsed > A.length * 60 ? ink(1, .62f, .58f) : white(A.started ? 1.f : .72f));
            button(PASTE, L"\uE77F", true, rx, 34); button(SNAP, L"\uE722", true, rx + 36, 34); button(LOCK, L"\uE72E", true, rx + 72, 34); button(HIDE, L"\uED1A", true, rx + 108, 34); button(CLOSE, L"\uE8BB", true, rx + 144, 34, false, D2D1_COLOR_F{1, .56f, .54f, 1});
            dc->DrawLine(D2D1::Point2F(16, BAR), D2D1::Point2F(w - 16, BAR), white(.10f), 1);
        }
        float top = bar ? BAR : 10, bottom = h - FOOT;
        for (int row = 0; row < 2 && A.panel; row++) if (Slide sl = sliderAt(row); sl.v) {
            auto t = track(row); float f = (*sl.v - sl.lo) / (sl.hi - sl.lo), kx = t.left + f * (t.right - t.left), cy = (t.top + t.bottom) / 2; A.hits.push_back({row ? SLIDER2 : SLIDER, D2D1::RectF(t.left - 12, cy - ROW / 2, t.right + 12, cy + ROW / 2)});
            label(sl.name, fUi.Get(), D2D1::RectF(PAD, cy - 14, PAD + 100, cy + 14), white(.85f));
            dc->FillRoundedRectangle(D2D1::RoundedRect(t, 2, 2), white(.22f)); dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(t.left, t.top, kx, t.bottom), 2, 2), ink(1, .78f, .38f)); dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy), 8, 8), white(1));
            wchar_t b[32]; int v = (int)std::lround(*sl.v); if (sl.v == &A.size) swprintf(b, 32, L"%d", v); else if (sl.v == &A.alpha) swprintf(b, 32, L"%d%%", (int)std::lround(*sl.v * 100)); else if (sl.v == &A.margin) swprintf(b, 32, L"%d%%", v); else if (sl.v == &A.wpm) swprintf(b, 32, L"%d wpm", v); else if (v) swprintf(b, 32, L"%d min", v); else swprintf(b, 32, L"Not set");
            label(b, fUi.Get(), D2D1::RectF(t.right + 20, cy - 14, w - 12, cy + 14), white(.95f));
        }
        if (A.panel) {
            float cy = BAR + 4 + ROW * (panelRows() - 1) + ROW / 2, x = PAD;
            if (A.panel == FONT) { x = chip(LEFT_, L"Left", x, cy, 64, A.align == 0); x = chip(CENTER_, L"Centre", x, cy, 72, A.align == 1); chip(RIGHT_, L"Right", x, cy, 64, A.align == 2); }
            if (A.panel == OPACITY) { label(L"Text", fUi.Get(), D2D1::RectF(x, cy - 14, x + 34, cy + 14), white(.85f)); x += 36; for (int i = 0; i < 5; i++) x = swatch(INK0 + i, INKS[i], x, cy, A.inkId == i); x += 14; label(L"Behind", fUi.Get(), D2D1::RectF(x, cy - 14, x + 48, cy + 14), white(.85f)); x += 50; for (int i = 0; i < 4; i++) x = swatch(PAPER0 + i, PAPERS[i], x, cy, A.paperId == i); x += 12; x = chip(MIRROR, L"Mirror", x, cy, 70, A.mirror); chip(FLIP, L"Flip", x, cy, 56, A.flip); }
            if (A.panel == SPEED) { x = chip(VOICE, L"Follow my voice", x, cy, 132, A.voice); x = chip(SLIDES, L"PowerPoint notes", x, cy, 138, A.slides); chip(CDOWN, L"Countdown", x, cy, 96, A.countdown); }
            top = BAR + 8 + ROW * panelRows();
        }
        A.hits.push_back({BODY, D2D1::RectF(8, top, w - 8, bottom)});
        if (concealed()) {
            std::wstring n = !A.flagOk ? L"This version of Windows cannot hide the window from screen capture, so the script is not shown." : A.shield == VISIBLE ? L"This window is showing up in a screen capture, so the script is not shown." : A.mirrored ? L"This display is duplicated. A projector or capture card shows everything on it, including this window." : L"This is a remote session. The person at the other end may see this window.";
            bool can = A.flagOk && A.shield != VISIBLE; float my = (top + bottom) / 2; label(n, fNotice.Get(), D2D1::RectF(PAD + 10, my - 64, w - PAD - 10, my + 12), white(1));
            if (can) { auto r = D2D1::RectF(w / 2 - 78, my + 20, w / 2 + 78, my + 52); A.hits.push_back({ACK, r}); dc->FillRoundedRectangle(D2D1::RoundedRect(r, 8, 8), white(A.hover == ACK ? .26f : .16f)); label(L"Show it anyway", fUiBold.Get(), r, white(1)); }
        } else if (script && bottom - top > 40) {
            float lh = A.size * 1.42f, ry = top + 12 + (bottom - top) * .10f; dc->PushAxisAlignedClip(D2D1::RectF(0, top + 1, w, bottom), D2D1_ANTIALIAS_MODE_ALIASED); const Tint& tc = INKS[A.inkId]; float dim = A.inkId ? .96f : .74f;
            A.area = D2D1::RectF(0, top, w, bottom); A.textX = PAD + w * A.margin / 100; A.textY = ry; dc->SetTransform(D2D1::Matrix3x2F(A.mirror ? -1.f : 1.f, 0, 0, A.flip ? -1.f : 1.f, A.mirror ? w : 0, A.flip ? top + bottom : 0));
            float fade = 1 - std::min(.3f, A.size * .9f / (bottom - top)); D2D1_GRADIENT_STOP st[6] = {{0, {1, 1, 1, .0f}}, {std::max(.01f, (ry - top - 4) / (bottom - top)), {1, 1, 1, dim}}, {std::min(.98f, (ry - top + 2) / (bottom - top)), {1, 1, 1, 1}}, {std::min(fade - .01f, (ry - top + 2 * lh) / (bottom - top)), {1, 1, 1, 1}}, {fade, {1, 1, 1, dim}}, {1, {1, 1, 1, .0f}}};
            for (auto& q : st) { q.color.r = tc.r; q.color.g = tc.g; q.color.b = tc.b; } ComPtr<ID2D1GradientStopCollection> sc; ComPtr<ID2D1LinearGradientBrush> gb; dc->CreateGradientStopCollection(st, 6, &sc); dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, top), D2D1::Point2F(0, bottom)), sc.Get(), &gb);
            for (auto& q : st) { q.color = {1, .78f, .38f, q.color.a > 0 ? 1.f : 0.f}; } ComPtr<ID2D1GradientStopCollection> ac; ComPtr<ID2D1LinearGradientBrush> ab; dc->CreateGradientStopCollection(st, 6, &ac); dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, top), D2D1::Point2F(0, bottom)), ac.Get(), &ab); auto amber = ink(1, .78f, .38f); for (auto& r : A.ranges) script->SetDrawingEffect(ab.Get(), DWRITE_TEXT_RANGE{r.pos, r.len});
            dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(13, ry + 5, 16, ry + lh - 5), 1.5f, 1.5f), amber); dc->DrawTextLayout(D2D1::Point2F(A.textX, ry - A.scroll), script.Get(), gb.Get()); dc->SetTransform(D2D1::Matrix3x2F::Identity()); dc->PopAxisAlignedClip();
            if (A.count > 0) { float cx = w / 2, cy = (top + bottom) / 2; dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), 30, 30), ink(1, .78f, .38f)); label(std::to_wstring((int)std::ceil(A.count)), fBig.Get(), D2D1::RectF(cx - 30, cy - 30, cx + 30, cy + 30), ink(.08f, .07f, .05f)); }
        }
        // footer
        std::wstring left; if (GetTickCount64() < A.toastEnd) left = A.toast; else if (auto* t = hintFor(A.hover)) left = t; else if (A.locked) left = L"Locked. Clicks pass through. Ctrl+Alt+L unlocks";
        else if (A.playing && A.holding) left = L"End of this slide's notes. Next slide continues"; else if (A.playing && A.voice && !speaking) left = L"Waiting for your voice";
        else left = A.visibleMode ? L"Demo mode: this window can be captured" : A.shield == HIDDEN ? L"Not in screen capture" : A.shield == VISIBLE ? L"Visible in screen capture" : L"Checking screen capture";
        label(left, fUi.Get(), D2D1::RectF(bar ? 20.f : 42.f, h - FOOT - 2, w - 230, h - 4), white(.82f));
        double leftS = A.words / A.wpm * 60 * (1 - std::clamp(A.scroll / A.layoutH, 0.f, 1.f)); wchar_t lb[40]; double behind = A.elapsed - std::clamp(A.scroll / A.layoutH, 0.f, 1.f) * A.length * 60; if (A.length >= 1 && A.started && std::fabs(behind) >= 5) swprintf(lb, 40, L"%ls %ls   %ls left", clock(std::fabs(behind)).c_str(), behind > 0 ? L"behind" : L"ahead", clock(leftS).c_str()); else swprintf(lb, 40, L"%ls left", clock(leftS).c_str()); fUi->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); label(lb, fUi.Get(), D2D1::RectF(w - 226, h - FOOT - 2, w - 24, h - 4), white(.82f)); fUi->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        float pw = (w - 40) * std::clamp(A.scroll / A.layoutH, 0.f, 1.f); dc->FillRectangle(D2D1::RectF(20, bottom, w - 20, bottom + 1), white(.10f)); if (pw > 1) dc->FillRectangle(D2D1::RectF(20, bottom, 20 + pw, bottom + 1.5f), ink(1, .78f, .38f));
    }
    HRESULT hr = dc->EndDraw(); dc->SetTarget(nullptr); if (SUCCEEDED(hr)) hr = chain->Present(1, 0);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || hr == (HRESULT)D2DERR_RECREATE_TARGET) { br.Reset(); dc.Reset(); d2d.Reset(); d2f.Reset(); visual.Reset(); compTarget.Reset(); comp.Reset(); chain.Reset(); d3d.Reset(); if (!initGraphics()) DestroyWindow(A.h); A.dirty = true; }
}

// ---------- input ----------
static Id hitTest(float x, float y) {
    float w = W(), h = H(); if (x > w - 16 && y > h - 16) return SIZE_RB; if (x > w - 6) return SIZE_R; if (y > h - 6) return SIZE_B;
    for (auto& t : A.hits) if (x >= t.r.left && x < t.r.right && y >= t.r.top && y < t.r.bottom) return t.id; return DRAG;
}
static void registerKeys() {
    const UINT m = MOD_CONTROL | MOD_ALT; struct { int id; UINT mod, vk; } k[] = {{1, m | MOD_NOREPEAT, VK_SPACE}, {2, m, VK_UP}, {3, m, VK_DOWN}, {4, m | MOD_NOREPEAT, 'L'}, {5, m | MOD_NOREPEAT, 'H'}, {6, m | MOD_NOREPEAT, 'R'}, {7, m, VK_OEM_PLUS}, {8, m, VK_OEM_MINUS}, {9, m, VK_NEXT}, {10, m, VK_PRIOR}, {11, m | MOD_NOREPEAT, 'C'}, {12, m | MOD_NOREPEAT, 'V'}, {13, m | MOD_NOREPEAT, 'N'}};
    int bad = 0; for (auto& x : k) if (!RegisterHotKey(A.h, x.id, x.mod, x.vk)) bad++; if (bad) { wchar_t b[96]; swprintf(b, 96, L"%d shortcut%ls already used by another app", bad, bad == 1 ? L" is" : L"s are"); toast(b); }
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    float s = 96.f / A.dpi, x = GET_X_LPARAM(lp) * s, y = GET_Y_LPARAM(lp) * s;
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_NCCALCSIZE: if (wp) return 0; break;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(h, nullptr); A.dirty = true; return 0;
    case WM_SETCURSOR: return TRUE;
    case WM_MOUSEMOVE: {
        if (A.press == SLIDER || A.press == SLIDER2) { slideTo(A.press == SLIDER2, x); return 0; }
        if (A.press == DRAG || A.press == SIZE_R || A.press == SIZE_B || A.press == SIZE_RB) {
            POINT p; GetCursorPos(&p); int dx = p.x - A.grab.x, dy = p.y - A.grab.y; RECT r = A.grabRect; int rw = r.right - r.left, rh = r.bottom - r.top;
            if (A.press == DRAG) SetWindowPos(h, nullptr, r.left + dx, r.top + dy, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            else SetWindowPos(h, nullptr, 0, 0, std::max(MulDiv((int)MIN_W, A.dpi, 96), rw + (A.press != SIZE_B ? dx : 0)), std::max(MulDiv((int)MIN_H, A.dpi, 96), rh + (A.press != SIZE_R ? dy : 0)), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); return 0;
        }
        Id id = hitTest(x, y); if (id != A.hover) { A.hover = id; A.dirty = true; } TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t);
        SetCursor(LoadCursor(nullptr, id == SIZE_RB ? IDC_SIZENWSE : id == SIZE_R ? IDC_SIZEWE : id == SIZE_B ? IDC_SIZENS : id == DRAG ? IDC_SIZEALL : id == BODY ? IDC_ARROW : IDC_HAND)); return 0; }
    case WM_MOUSELEAVE: A.hover = NONE; A.dirty = true; return 0;
    case WM_LBUTTONDOWN: A.press = hitTest(x, y); SetCapture(h); A.grab = POINT{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ClientToScreen(h, &A.grab); GetWindowRect(h, &A.grabRect); if (A.press == SLIDER || A.press == SLIDER2) slideTo(A.press == SLIDER2, x); A.dirty = true; return 0;
    case WM_LBUTTONUP: { Id p = A.press; A.press = NONE; ReleaseCapture(); if (p == hitTest(x, y)) { if (p == BODY) goTo(x, y); else act(p); } if (p == DRAG || p == SLIDER || p == SLIDER2 || (p >= SIZE_R && p <= SIZE_RB)) save(); A.dirty = true; return 0; }
    case WM_CAPTURECHANGED: A.press = NONE; return 0;
    case WM_MOUSEWHEEL: scrollBy(-GET_WHEEL_DELTA_WPARAM(wp) / 120.f * A.size * 1.42f * 1.5f); return 0;
    case WM_HOTKEY: switch (wp) { case 1: play(); break; case 2: scrollBy(-A.size * 1.42f); break; case 3: scrollBy(A.size * 1.42f); break; case 4: setLock(!A.locked); break; case 5: setHidden(!A.hidden); break; case 6: reset(); break; case 7: nudgeSize(2); break; case 8: nudgeSize(-2); break; case 9: jump(1); break; case 10: jump(-1); break; case 11: snap(); break; case 12: setVoice(!A.voice); break; case 13: setSlides(!A.slides); break; } return 0;
    case WM_DROPFILES: { wchar_t p[MAX_PATH]; if (DragQueryFileW((HDROP)wp, 0, p, MAX_PATH)) openPath(p); DragFinish((HDROP)wp); return 0; }
    case WM_TIMER:
        if (wp == 1) checkCapture();
        if (wp == 2) { checkDisplays(); SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); if (!A.path.empty()) { WIN32_FILE_ATTRIBUTE_DATA d; if (GetFileAttributesExW(A.path.c_str(), GetFileExInfoStandard, &d) && CompareFileTime(&d.ftLastWriteTime, &A.stamp) != 0) openPath(A.path, true); } }
        return 0;
    case WM_DISPLAYCHANGE: checkDisplays(); rescue(); return 0;
    case WM_APP + 10: onDeck((Deck*)lp); return 0;
    case WM_APP + 12: onPaste(wp != 0, (std::wstring*)lp); return 0;
    case WM_APP + 11: if ((int)wp == micRun && A.voice) { A.voice = false; speaking = false; toast((HRESULT)lp == E_ACCESSDENIED ? L"Windows is blocking the microphone. Steady scrolling" : L"No microphone available. Steady scrolling"); } return 0;
    case WM_DPICHANGED: { A.dpi = HIWORD(wp); RECT* r = (RECT*)lp; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); buildLayout(); return 0; }
    case WM_SIZE: if (chain && LOWORD(lp)) { dc->SetTarget(nullptr); chain->ResizeBuffers(0, LOWORD(lp), HIWORD(lp), DXGI_FORMAT_UNKNOWN, 0); buildLayout(); draw(); } return 0;
    case WM_APP + 1: if (!A.test) break; return A.shield | (A.playing << 4) | (A.locked << 5) | (A.hidden << 6) | (concealed() << 7) | ((int)A.scroll << 8);      // read by the test harness
    case WM_APP + 5: if (!A.test) break; speaking = testGate.feed(-(float)(int)wp, GetTickCount64()); return speaking;      // feeds one loudness value to the voice gate
    case WM_APP + 6: if (!A.test) break; return wp == 0 ? A.slide : wp == 1 ? (int)A.wpm : wp == 2 ? A.voice | A.slides << 1 | A.mirror << 2 | A.flip << 3 | A.align << 4 | A.inkId << 8 | A.paperId << 12 : wp == 3 ? (int)A.sections.size() : wp == 4 ? (int)posY(A.slide ? A.sections[A.slide - 1].pos : 0) : wp == 5 ? (int)slideEnd() : wp == 6 ? A.holding : (int)A.target;
    case WM_APP + 4: return A.test ? A.words : 0;
    case WM_APP + 3: if (A.test) SetWindowDisplayAffinity(h, WDA_NONE); return 0;      // simulates Windows dropping the protection
    case WM_APP + 2: if (!A.test) break; for (auto& t : A.hits) if (t.id == (Id)wp) { POINT p{(LONG)((t.r.left + t.r.right) / 2 / s), (LONG)((t.r.top + t.r.bottom) / 2 / s)}; ClientToScreen(h, &p); return MAKELRESULT(p.x, p.y); } return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_QUERYENDSESSION: save(); return TRUE;
    case WM_DESTROY: save(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    CreateMutexW(nullptr, FALSE, L"Local\\TeleprompterHud"); if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); std::wstring file; int n; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &n); for (int i = 1; i < n; i++) if (!wcscmp(av[i], L"--visible")) A.visibleMode = true; else file = av[i]; LocalFree(av);
    A.test = GetEnvironmentVariableW(L"TELEPROMPTER_TEST", nullptr, 0) != 0;
    std::wstring ini = dataDir() + L"\\settings.ini"; auto num = [&](const wchar_t* k, int d) { return (float)GetPrivateProfileIntW(L"hud", k, d, ini.c_str()); };
    A.size = std::clamp(num(L"size", 30), TEXT_MIN, TEXT_MAX); A.alpha = std::clamp(num(L"opacity", 82) / 100, ALPHA_MIN, 1.f); A.wpm = std::clamp(num(L"wpm", 130), WPM_MIN, WPM_MAX);
    A.margin = std::clamp(num(L"margin", 0), 0.f, MARGIN_MAX); A.length = std::clamp(num(L"length", 0), 0.f, LENGTH_MAX); A.align = std::clamp((int)num(L"align", 0), 0, 2); A.inkId = std::clamp((int)num(L"ink", 0), 0, 4); A.paperId = std::clamp((int)num(L"paper", 0), 0, 3); A.mirror = num(L"mirror", 0) != 0; A.flip = num(L"flip", 0) != 0; A.countdown = num(L"countdown", 1) != 0;
    MONITORINFO mi{sizeof mi}; HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY); GetMonitorInfoW(mon, &mi); UINT sys = GetDpiForSystem(); int w = MulDiv(760, sys, 96), h = MulDiv(330, sys, 96), x = (mi.rcMonitor.left + mi.rcMonitor.right - w) / 2, y = mi.rcMonitor.top + MulDiv(4, sys, 96);
    wchar_t rb[128]; GetPrivateProfileStringW(L"hud", L"rect", L"", rb, 128, ini.c_str()); int a, b, c, d; if (swscanf(rb, L"%d %d %d %d", &a, &b, &c, &d) == 4 && c >= 300 && d >= 100) { RECT r{a, b, a + c, b + d}; if (MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) { x = a; y = b; w = std::max(c, MulDiv((int)MIN_W, sys, 96)); h = std::max(d, MulDiv((int)MIN_H, sys, 96)); } }
    WNDCLASSW wc{}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = L"TeleprompterHud"; RegisterClassW(&wc);
    A.h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_NOREDIRECTIONBITMAP, L"TeleprompterHud", L"Teleprompter", WS_POPUP, x, y, w, h, nullptr, nullptr, inst, nullptr); if (!A.h) return 1;
    protect(); A.dpi = GetDpiForWindow(A.h); if (!initGraphics()) return 2; checkDisplays(); std::wstring t;
    if (file.empty()) { wchar_t p[MAX_PATH]; GetPrivateProfileStringW(L"hud", L"file", L"", p, MAX_PATH, ini.c_str()); file = p; }
    if (file.empty() || !openPath(file)) { if (readFile(dataDir() + L"\\script.txt", t, nullptr) && !t.empty()) setScript(t); else setScript(SAMPLE); }
    A.toast.clear(); A.toastEnd = 0; DragAcceptFiles(A.h, TRUE); registerKeys(); draw(); ShowWindow(A.h, SW_SHOWNOACTIVATE); SetTimer(A.h, 1, 500, nullptr); SetTimer(A.h, 2, 1000, nullptr);
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); MSG m; bool toastOn = false;
    for (;;) {
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return 0; TranslateMessage(&m); DispatchMessageW(&m); }
        QueryPerformanceCounter(&t1); float dt = std::min(.1f, (float)(t1.QuadPart - t0.QuadPart) / f.QuadPart); t0 = t1;
        if (A.playing && A.count > 0) { A.count = std::max(0.f, A.count - dt); A.dirty = true; }
        else if (A.playing) {
            A.elapsed += dt; A.pace += ((!A.voice || speaking ? 1.f : 0.f) - A.pace) * (1 - std::exp(-dt * 6)); float v = A.words ? A.layoutH / (A.words / A.wpm * 60) * A.pace : 0, end = slideEnd(); A.holding = A.slides && A.slide < (int)A.sections.size() && A.target >= end - 1;
            if (A.target < end) { float step = std::min(v * dt, end - A.target); A.scroll += step; A.target += step; } if (A.target >= A.layoutH) { A.target = A.scroll = A.layoutH; A.playing = false; } A.dirty = true;
        }
        if (std::fabs(A.target - A.scroll) > .3f) { A.scroll += (A.target - A.scroll) * (1 - std::exp(-dt * 14)); A.dirty = true; } else A.scroll = A.target;
        bool on = GetTickCount64() < A.toastEnd; if (on != toastOn) { toastOn = on; A.dirty = true; }
        if (A.dirty) { A.dirty = false; draw(); } else if (!A.playing) MsgWaitForMultipleObjects(0, nullptr, FALSE, 200, QS_ALLINPUT);
    }
}
