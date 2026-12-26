// VeilPrompter: a floating script window that the presenter can see and screen capture cannot.
//
// Rules this file keeps, each one taken from measurements in docs/measurements.md:
//   1. The app owns exactly one top-level window. Menus, tooltips, dialogs and combo lists start unprotected, so none are used.
//   2. Capture exclusion is set before the window is first shown.
//   3. The window is never hidden with SW_HIDE, because on build 20348 it comes back as a black box in captures.
//      "Hide" draws an empty, click-through window instead.
//   4. The window starts without WS_EX_LAYERED. Click-through adds it later, after exclusion is in place.
//   5. Typing happens in this window too. Input method pop-ups are separate, unprotected windows, so they are switched off.
//   6. The flag is not trusted. The app looks for its own pixels in a real screen capture and blanks the script if it finds them.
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
#include <imm.h>
#include <filter.h>
#include <propsys.h>
#include <shlwapi.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d2d1_1.h>
#include <d2d1effects.h>
#ifdef _MSC_VER
#pragma comment(lib, "dxguid.lib")
#endif
#include <dwrite_3.h>
#include <wincodec.h>
#include <dcomp.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "voice.h"
#include "split.h"
#include "ear.h"
#include "mic.h"
#include "compat.h"
#include "watch.h"
#include "files.h"
#include "diagnostics.h"
#include "assistant_iface.h"
#include "motion.h"
#include "glass.h"
using Microsoft::WRL::ComPtr;
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif
#ifndef WM_DWMCOMPOSITIONCHANGED
#define WM_DWMCOMPOSITIONCHANGED 0x031E
#endif

// ---------- state ----------
enum Id { NONE, RESET, FONT, OPACITY, SPEED, PLAY, PASTE, SNAP, LOCK, HIDE, CLOSE, SLIDER, DRAG, SIZE_R, SIZE_B, SIZE_RB, BODY,
    SLIDER2, LEFT_, CENTER_, RIGHT_, MIRROR, FLIP, VOICE, SLIDES, CDOWN, INK0, INK4 = INK0 + 4, PAPER0, PAPER3 = PAPER0 + 3,
    WRITE, DONE, HEADING, BULLET, CUE, FRESH, UNDO, REDO, EDIT, TALK, REPORT, DECK, MIC, MICOFF, MIC0, MIC9 = MIC0 + 32,
    WINMODE, TOPMOST, HOTKEYS, FOCUSPAUSE, DIAGLOG, DIAGEXP, DIAGCLEAR, SCRIPT, SETTINGS, OPENFILE, MODE0, MODE2 = MODE0 + 2, FILE0, FILE31 = FILE0 + 31, SEEK, PREV, NEXT, ZOOM, PAPER4, THUMB0, THUMB4 = THUMB0 + 4, SIZE_L, SIZE_U, SIZE_LT, SIZE_RT, SIZE_LB, SMALLER, BIGGER, SLOWER, FASTER, CLEARER, DENSER, SLIDE_PREV, SLIDE_NEXT, SLIDE_WORDS, SLIDE_SCRIPT, SLIDE_BACK, SPREAD, SPREAD_NOT, PICS0, PICS39 = PICS0 + 39, HUSH, OPENLY, WAITING, UNAIDED, READFILE,
    LIBRARY, KEYS, RUN, LIBNEW, PACE, AGAIN, SCRIPT0, SCRIPT31 = SCRIPT0 + 31, DROP0, DROP31 = DROP0 + 31 };      // MIC0 is Automatic, then one for each microphone; append new IDs after MIC9 to preserve test-harness enum values
enum Shield { UNKNOWN, HIDDEN, VISIBLE };
struct Hit { Id id; D2D1_RECT_F r; };
struct Section { UINT32 pos; std::wstring name; };
enum Kind { CUES, HEADS, DOTS_ };
struct Range { UINT32 pos, len; Kind kind; };
struct Parsed { std::wstring text; std::vector<Section> sections; std::vector<Range> ranges; std::vector<UINT32> lines, stops; int words = 0, pointWords = 0, points = 0; };

static const float BAR = 50, FOOT = 34, DOCK = 60, DOCK_BIG = 92, ROW = 36, PAD = 28, SEEK_X = 26, MIN_W = 700, MIN_H = 308, STAGE = 330, STAGE_H = 440;      // panelTop(): where a panel starts; DOCK: the player under the text, FOOT: the thin line there while it is locked or written in
static const int THUMBS = 5;
static const float TEXT_MIN = 20, TEXT_MAX = 120, WPM_MIN = 60, WPM_MAX = 240, MARGIN_MAX = 30, LENGTH_MAX = 90;
static const float GLASS_MIN = .10f, GLASS_MAX = .90f;      // how dark the glass is while the script runs. The words then carry their own dark halo
static const float ALPHA_MIN = 0.80f;    // every word stays at 4.5:1 or better even over a pure white or black page: probe/rc/contrast.py
using Rgb = D2D1_COLOR_F;
struct Tint { const wchar_t* name; Rgb onDark, onLight; };
static const Tint INKS[5] = {{L"White", {1, 1, 1, 1}, {.07f, .07f, .10f, 1}}, {L"Yellow", {1, .93f, .55f, 1}, {.33f, .22f, 0, 1}}, {L"Mint", {.66f, .97f, .80f, 1}, {.01f, .28f, .16f, 1}}, {L"Sky", {.66f, .84f, 1, 1}, {.03f, .20f, .50f, 1}}, {L"Pink", {1, .84f, .89f, 1}, {.50f, .05f, .23f, 1}}};
struct Theme { const wchar_t* name; Rgb top, low, glowA, glowB, acc, fillA, fillB, onFill, dot; float light; };      // dot: how it is shown in the Look panel
static const Theme THEMES[5] = {
    {L"Graphite", {.090f, .090f, .110f, 1}, {.072f, .072f, .090f, 1}, {.220f, .220f, .295f, .20f}, {.250f, .220f, .260f, .18f}, {1, .78f, .38f, 1}, {1, .84f, .52f, 1}, {1, .62f, .32f, 1}, {.13f, .07f, .02f, 1}, {.24f, .25f, .34f, 1}, 0},
    {L"Black", {0, 0, 0, 1}, {0, 0, 0, 1}, {.06f, .06f, .07f, .40f}, {.05f, .05f, .06f, .30f}, {1, .78f, .38f, 1}, {1, .84f, .52f, 1}, {1, .66f, .30f, 1}, {.13f, .07f, .02f, 1}, {0, 0, 0, 1}, 0},
    {L"Ocean", {.022f, .085f, .155f, 1}, {.012f, .032f, .095f, 1}, {.020f, .285f, .330f, .60f}, {.185f, .140f, .500f, .55f}, {.52f, .93f, .89f, 1}, {.60f, .97f, .90f, 1}, {.20f, .68f, .88f, 1}, {.01f, .10f, .14f, 1}, {.10f, .46f, .60f, 1}, 0},
    {L"Sakura", {.165f, .042f, .088f, 1}, {.095f, .022f, .060f, 1}, {.460f, .130f, .230f, .55f}, {.400f, .070f, .210f, .50f}, {1, .76f, .82f, 1}, {1, .72f, .78f, 1}, {.98f, .40f, .54f, 1}, {.17f, .02f, .06f, 1}, {.80f, .32f, .46f, 1}, 0},
    {L"Frost", {.992f, .990f, .984f, 1}, {.968f, .966f, .960f, 1}, {1, 1, 1, .50f}, {.930f, .925f, .940f, .40f}, {.56f, .16f, .01f, 1}, {1, .66f, .38f, 1}, {.98f, .40f, .18f, 1}, {.17f, .05f, 0, 1}, {.97f, .96f, .98f, 1}, 1}};
static const Theme CLEAR = {L"Clear", {.030f, .030f, .042f, 1}, {.022f, .022f, .032f, 1}, {0, 0, 0, 0}, {0, 0, 0, 0}, {1, .84f, .46f, 1}, {1, .84f, .52f, 1}, {1, .62f, .32f, 1}, {.13f, .07f, .02f, 1}, {0, 0, 0, 1}, 0};      // while the script runs, on any theme

// The app shows itself in captures only after somebody pressed Normal at the top (A.open). The tests need another way, to prove that their cameras work, so they build a
// second program from this file with CAPTURE_CONTROL defined. In the app these are constants and the code behind them is gone.
#ifdef CAPTURE_CONTROL
static bool showInCaptures = false, pretendDuplicated = false, listing = false;
#else
static constexpr bool showInCaptures = false, pretendDuplicated = false, listing = false;
#endif

static struct {
    HWND h; UINT dpi = 96; bool test = false;
    float size = 30, alpha = 0.86f, glass = 0.35f, wpm = 130;
    std::wstring raw, text, path; FILETIME stamp{}; DWORD stampSize = 0; int words = 0;
    std::vector<Section> sections; std::vector<Range> ranges; std::vector<UINT32> lines, stops; int points = 0; bool byPoint = false;      // lines: where each line of raw starts in text; stops: headings and points
    float scroll = 0, target = 0, layoutH = 1; bool playing = false, started = false; double elapsed = 0;
    bool locked = false, hidden = false; Id panel = NONE, hover = NONE, press = NONE;
    Shield shield = UNKNOWN; int phase = 0, seen = 0, unseen = 0; bool flagOk = false;
    bool mirrored = false, remote = false;
    bool open = false, openTop = true, gone = false; compat::PresentationMode openFrom = compat::MODE_OVERLAY_HUD; ULONGLONG armed = 0, whyEnd = 0, armedAt = 0; std::map<std::wstring, ULONGLONG> allowed; watch::Seen asked; unsigned sign = 0; std::wstring whyHid;      // open: an ordinary window that captures contain. Never kept: the app starts hidden. armed: until when a second press opens it. allowed: the signs that were there when it was opened, and when each was last seen. asked: the ones that the question was about. gone: out of sight because the screen is duplicated
    std::wstring toast; ULONGLONG toastEnd = 0;
    std::vector<Hit> hits; D2D1_POINT_2F mouse{-999, -999}; float tall = 0; int modeBefore = 0; POINT grab{}; RECT grabRect{}; bool dirty = true, dotDirty = false;
    D2D1_POINT_2F dot{};
    float margin = 0, length = 0, count = 0, pace = 1; int align = 0, inkId = 0, paperId = 0; bool mirror = false, flip = false, countdown = true;
    bool voice = false, slides = false, meter = false; std::wstring micId; int micTop = 0; int slide = 0; std::wstring ownRaw, ownPath; bool holding = false; bool writing = false, focus = false; HWND before = nullptr;
    D2D1_RECT_F area{}; float textX = 0, textY = 0;
    compat::PresentationMode mode = compat::MODE_OVERLAY_HUD;
    bool alwaysOnTop = true, globalHotkeys = true, pauseOnFocusLoss = false, identifyCallApps = true, allowSpeech = true, layeredFallback = false;
    bool osSupported = true, dwmComposing = true; DWORD affinityVal = 0, affinityErr = 0;
    int monitorCount = 1, hkOk = 0, hkFail = 0; DWORD lastHkErr = 0;
    int gfxFailCount = 0; ULONGLONG lastGfxRetry = 0;
    std::wstring osVersionStr, gfxBackend, dxgiAdapter, testId;
    int dxgiAdapterCount = 0;
    bool elevated = false, dxgiSoftwareAdapter = false; bool deckOpen = false, hideTold = false; ULONGLONG hoverAt = 0; bool used = false, stage = false; int thumbTop = 0; int fileTop = 0, runTop = 0; bool decks = false;
    double lastFrameRenderMs = 0.0, lastCaptureCheckMs = 0.0, lastDisplayPollMs = 0.0;
    diag::Logger log;
    assistant::AssistantModule assistant;
} A;


static const UINT BUFFERS = 3; static ComPtr<ID3D11Device> d3d; static ComPtr<IDXGISwapChain1> chain; static ComPtr<ID2D1Factory1> d2f; static ComPtr<ID2D1Device> d2d; static ComPtr<ID2D1DeviceContext> dc;
static ComPtr<IDCompositionDevice> comp; static ComPtr<IDCompositionTarget> compTarget; static ComPtr<IDCompositionVisual> visual;
static ComPtr<IDWriteFactory> dw; static ComPtr<IDWriteTextFormat> fUi, fUiBold, fSmall, fIcon, fTimer, fNotice, fBig, fClock; static ComPtr<IDWriteTextLayout> script; static ComPtr<ID2D1SolidColorBrush> br, amberBr;
static ComPtr<ID2D1LinearGradientBrush> scriptGrad, amberGrad;
static ComPtr<ID2D1LinearGradientBrush> saidGrad, freshGrad;      // the words that were said, and the ones that were said just now
static int gradInkId = -1; static float gradSize = -1, gradTop = -1, gradBot = -1; static bool gradScriptDirty = true;
#ifdef CAPTURE_CONTROL
static int testLose = 0, testFailInit = 0; static HRESULT testFrame = S_OK;      // the tests lose the graphics device on purpose: 1 while drawing, 2 while resizing; the next testFailInit attempts to make a new one fail
#endif
static HDC dotMemDc = nullptr; static HBITMAP dotBmp = nullptr;
static std::wstring uiFont, iconFont; static ComPtr<IDWriteFontCollection> brand;      // Outfit, which is in the program itself
static double qpcMs(LARGE_INTEGER t0, LARGE_INTEGER t1) { static LARGE_INTEGER freq{}; if (!freq.QuadPart) QueryPerformanceFrequency(&freq); return freq.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / freq.QuadPart : 0.0; }

static float wholeW() { RECT r{}; GetClientRect(A.h, &r); return r.right * 96.f / A.dpi; }
static float H() { RECT r{}; GetClientRect(A.h, &r); return r.bottom * 96.f / A.dpi; }
static float X0() { return !A.mirror && !A.flip && H() >= STAGE_H && wholeW() >= MIN_W + STAGE ? STAGE : 0; }      // how wide the stage is. A window that is small, or read in a mirror, has none
static float W() { return wholeW() - X0(); }      // the part with the script. Everything is placed from its left edge
static void toast(const std::wstring& t) { A.toast = t; A.toastEnd = GetTickCount64() + 2600; A.dirty = true; }
static bool sample = false;      // nobody has put a script in yet
static bool shown() { return showInCaptures || A.open; }
static bool concealed() { return !A.open && (A.mirrored || A.remote || (!shown() && (!A.osSupported || !A.dwmComposing || !A.flagOk || A.shield == VISIBLE))); }
// The button that says who can see this window, over everything else and never away. Lower where there is less room.
static float band() { return A.locked ? 36.f : H() < 400 ? 40.f : 60.f; }
static float barMid() { return band() + BAR / 2; }
static float barEnd() { return band() + BAR; }
static float panelTop() { return barEnd() + 6; }      // where a panel starts

// ---------- script ----------
static const wchar_t* SAMPLE =
L"# Welcome\nThis window is on your screen, and stays out of screen sharing and recordings.\n\n"
L"# 1. Choose your file\nPress the big button above. A presentation, a document, any file: it opens in its own app, and this window stays beside it.\n\n"
L"# 2. Add what you want to say\nType or paste your points for each slide or page. They are kept here, and your file stays unchanged.\n\n"
L"# 3. Press play\nYour points move at your speed while you talk. Click any line to continue from there. [pause]\n";

static void rowsChanged(); static void collectWords(); static int scriptVersion = 0;      // another text, or the same one laid out anew
static void buildLayout() {
    if (!dw) return;
    float w = std::max(120.f, W() * (1 - 2 * A.margin / 100) - 2 * PAD - 8); static UINT32 line = 0; static float into = 0, at = -1; const bool same = script && A.layoutH > 1; const float whole = A.layoutH, was = A.target;
    if (same && std::fabs(A.target - at) > .5f) { BOOL in, tr; DWRITE_HIT_TEST_METRICS q; if (SUCCEEDED(script->HitTestPoint(0, A.target + 1, &tr, &in, &q))) { line = q.textPosition; into = q.height > 0 ? std::clamp((A.target - q.top) / q.height, -1.f, 1.f) : 0; } }      // the line being read stays where it is, however often the size changes. A small heading sits a little lower than its line, so into can be below zero
    ComPtr<IDWriteTextFormat> f; dw->CreateTextFormat(uiFont.c_str(), brand.Get(), DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, A.size, L"", &f);
    f->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, A.size * 1.42f, A.size * 1.08f); f->SetTextAlignment(A.align == 1 ? DWRITE_TEXT_ALIGNMENT_CENTER : A.align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
    script.Reset(); dw->CreateTextLayout(A.text.c_str(), (UINT32)A.text.size(), f.Get(), w, 1e6f, &script); if (!script) return;
    for (auto& r : A.ranges) { DWRITE_TEXT_RANGE t{r.pos, r.len}; script->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD, t); if (r.kind != DOTS_) script->SetFontSize(A.size * (r.kind == HEADS ? 0.62f : 0.72f), t); }
    gradScriptDirty = true; scriptVersion++;
    DWRITE_TEXT_METRICS m; script->GetMetrics(&m); A.layoutH = std::max(1.f, m.height); { FLOAT px, py; DWRITE_HIT_TEST_METRICS q; A.scroll = A.target = !same ? 0 : was >= whole - 1 ? A.layoutH : line < A.text.size() && SUCCEEDED(script->HitTestTextPosition(line, FALSE, &px, &py, &q)) ? std::min(A.layoutH, py + into * q.height) : 0; A.scroll = A.target = std::max(0.f, A.target); at = same ? A.target : -1; } A.dirty = true; rowsChanged();
}
static size_t bulletAt(const std::wstring& l) { size_t k = l.find_first_not_of(L" \t"); return k != std::wstring::npos && wcschr(L"-*\u2022\u2013", l[k]) && (k + 1 == l.size() || l[k + 1] == L' ') ? k : std::wstring::npos; }      // "- text" is a speaking point
static Parsed parse(const std::wstring& raw) {
    Parsed P; size_t i = 0;
    while (i <= raw.size()) {
        size_t e = raw.find(L'\n', i); if (e == std::wstring::npos) e = raw.size(); std::wstring line = raw.substr(i, e - i); i = e + 1;
        while (!line.empty() && (line.back() == L'\r' || line.back() == L' ')) line.pop_back();
        UINT32 at = (UINT32)P.text.size(); P.lines.push_back(at);
        if (!line.empty() && line[0] == L'#') {
            size_t k = line.find_first_not_of(L"# "); line = k == std::wstring::npos ? L"" : line.substr(k);
            P.sections.push_back({at, line}); P.ranges.push_back({at, (UINT32)line.size(), HEADS}); P.stops.push_back(at);
        } else {
            size_t dot = bulletAt(line), c = 0; if (dot != std::wstring::npos && line.find_first_not_of(L" \t", dot + 1) == std::wstring::npos) { line.clear(); dot = std::wstring::npos; }      // a point that was not written yet
            int before = P.words; if (dot != std::wstring::npos) { line[dot] = L'\u2022'; P.ranges.push_back({at + (UINT32)dot, 1, DOTS_}); P.stops.push_back(at); P.points++; c = dot + 1; }
            bool in = false, cue = false; size_t cs = 0;
            for (; c < line.size(); c++) {
                if (line[c] == L'[') { cue = true; cs = c; } if (line[c] == L']' && cue) { cue = false; P.ranges.push_back({at + (UINT32)cs, (UINT32)(c - cs + 1), CUES}); in = false; continue; }
                bool sp = iswspace(line[c]) != 0; if (!sp && !in && !cue) P.words++; in = !sp;
            }
            if (dot != std::wstring::npos) P.pointWords += P.words - before;
        }
        P.text += line; if (i <= raw.size()) P.text += L'\n';
    }
    return P;
}
static void setScript(const std::wstring& raw) {
    Parsed P = parse(raw); A.raw = raw; sample = raw == SAMPLE; A.text = std::move(P.text); A.sections = std::move(P.sections); A.ranges = std::move(P.ranges); A.lines = std::move(P.lines); A.stops = std::move(P.stops); A.words = P.words; A.points = P.points;
    A.byPoint = P.points && P.pointWords * 2 >= P.words;      // mostly points: you talk around them, so words per minute says nothing about the time they take
    A.scroll = A.target = 0; A.layoutH = 1; A.playing = false; buildLayout(); if (A.voice) collectWords();
}
static double talkSeconds() { return A.byPoint ? A.length * 60. : A.words / A.wpm * 60.; }      // 0: nothing to scroll by
static const std::wstring& apart() { static const std::wstring d = [] { wchar_t p[MAX_PATH] = L""; DWORD n = GetEnvironmentVariableW(L"TELEPROMPTER_TEST", nullptr, 0) ? GetEnvironmentVariableW(L"TELEPROMPTER_DATA", p, MAX_PATH) : 0; return n && n < MAX_PATH ? std::wstring(p) : std::wstring(); }(); return d; }      // for tests on a PC that is in use: a folder of its own, beside the app that is open
static std::wstring dataDir() { if (!apart().empty()) { CreateDirectoryW(apart().c_str(), nullptr); return apart(); } wchar_t p[MAX_PATH]; if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, p))) return L"."; std::wstring d = std::wstring(p) + L"\\Teleprompter"; CreateDirectoryW(d.c_str(), nullptr); return d; }
static DWORD readSize = 0;      // of the last file read by the window's thread
static bool readFile(const std::wstring& p, std::wstring& out, FILETIME* ft) {
    HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{}; if (!GetFileSizeEx(f, &sz) || sz.QuadPart > 4 << 20) { CloseHandle(f); return false; }
    std::string b((size_t)sz.QuadPart, 0); DWORD n = 0; BOOL ok = ReadFile(f, &b[0], (DWORD)b.size(), &n, nullptr); if (ft) GetFileTime(f, nullptr, nullptr, ft); CloseHandle(f); if (!ok) return false; b.resize(n); readSize = n;
    if (n >= 2 && (BYTE)b[0] == 0xFF && (BYTE)b[1] == 0xFE) { out.assign((const wchar_t*)(b.data() + 2), (n - 2) / 2); return true; }
    size_t o = n >= 3 && (BYTE)b[0] == 0xEF && (BYTE)b[1] == 0xBB && (BYTE)b[2] == 0xBF ? 3 : 0; UINT cp = CP_UTF8;
    int k = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, b.data() + o, (int)(n - o), nullptr, 0); if (!k && n > o) { cp = CP_ACP; k = MultiByteToWideChar(cp, 0, b.data() + o, (int)(n - o), nullptr, 0); }
    out.resize(k); if (k) MultiByteToWideChar(cp, 0, b.data() + o, (int)(n - o), &out[0], k); return true;
}
// Settings and scripts are written by a worker, because a busy disk can hold a write up for a second or more, and the window must go on.
// Only the newest text of each file waits: older ones no longer matter.
typedef std::vector<std::pair<std::wstring, std::wstring>> Settings;
struct Disk { std::mutex m; std::condition_variable wake, idle; Settings next; std::map<std::wstring, std::wstring> files, writing; bool waiting = false, busy = false, started = false; };
static Disk& disk = *new Disk;      // never freed: the worker still waits on it when the app ends
static bool writeNow(const std::wstring& p, const std::wstring& t) {
    static std::map<std::wstring, std::wstring> last; if (auto i = last.find(p); i != last.end() && i->second == t && GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) return true;      // settings are saved on every click, the script only when it changed
    int k = WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), nullptr, 0, nullptr, nullptr); std::string b(k, 0); if (k) WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), &b[0], k, nullptr, nullptr);
    std::wstring part = p + L".part"; HANDLE f = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0; bool ok = WriteFile(f, b.data(), (DWORD)b.size(), &n, nullptr) && n == b.size(); CloseHandle(f); if (ok) ok = MoveFileExW(part.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (ok) last[p] = t; return ok;      // the old text survives a crash of the app or a full disk
}
static void diskThread(HWND h, std::wstring ini) {
    std::map<std::wstring, std::wstring> saved;      // write only what changed; what failed is tried again with the next set
    for (std::unique_lock<std::mutex> l(disk.m);;) {
        disk.wake.wait(l, [] { return disk.waiting; }); Settings now = std::move(disk.next); disk.next.clear(); auto files = std::move(disk.files); disk.files.clear(); disk.writing = files; disk.waiting = false; disk.busy = true; l.unlock();
        bool ok = true; for (auto& f : files) { ok = writeNow(f.first, f.second) && ok; l.lock(); disk.writing.erase(f.first); disk.idle.notify_all(); l.unlock(); }
        for (auto& [k, v] : now) { auto it = saved.find(k); if (it != saved.end() && it->second == v) continue; if (WritePrivateProfileStringW(L"hud", k.c_str(), v.c_str(), ini.c_str())) saved[k] = v; }
        l.lock(); disk.busy = false; if (!disk.waiting) disk.idle.notify_all(); if (!files.empty()) PostMessageW(h, WM_APP + 17, ok, 0);
    }
}
static void diskWork(std::unique_lock<std::mutex>&) { disk.waiting = true; if (!disk.started) { disk.started = true; std::thread(diskThread, A.h, dataDir() + L"\\settings.ini").detach(); } disk.wake.notify_one(); }
static void writeFile(const std::wstring& p, const std::wstring& t) { std::unique_lock<std::mutex> l(disk.m); disk.files[p] = t; diskWork(l); }
static bool stillWriting() { std::lock_guard<std::mutex> l(disk.m); return disk.waiting || disk.busy; }
static void allWritten() { std::unique_lock<std::mutex> l(disk.m); disk.idle.wait(l, [] { return !disk.waiting && !disk.busy; }); }      // before the app ends, or reads one of these files again
static void decksWritten() {      // the points of decks and documents, without waiting for scripts and settings: the window asks for this
    auto any = [](const std::map<std::wstring, std::wstring>& f) { return std::any_of(f.begin(), f.end(), [](const auto& i) { return i.first.find(L"\\decks\\") != std::wstring::npos; }); };
    std::unique_lock<std::mutex> l(disk.m); disk.idle.wait(l, [&] { return !any(disk.files) && !any(disk.writing); });
}
#include "library.h"
#include "rehearsal.h"
static void leaveSlides(bool restore); static void setSlides(bool on); static float posY(UINT32 pos); static void insertText(const std::wstring& t); static void remember(const std::wstring& old); static bool offer(const std::wstring& t, bool own); static bool E_deck(); static bool canAdd(); static void finishWrite(); static bool commit(); static void newRun(); static bool keeps(); static const wchar_t* keptToo();
// Word, PDF and similar files are read with the text reader Windows itself uses to index them, on a worker thread. The file is only read.
static bool isDocument(const std::wstring& p) { size_t k = p.find_last_of(L'.'); if (k == std::wstring::npos) return false; for (const wchar_t* e : {L".docx", L".doc", L".pdf", L".rtf", L".odt"}) if (!_wcsicmp(p.c_str() + k, e)) return true; return false; }
static ComPtr<IFilter> streamFilter(const std::wstring& p) {      // the PDF reader in Windows takes a stream, which LoadIFilter does not offer it
    auto value = [](const std::wstring& key) { wchar_t v[64] = L""; DWORD n = sizeof v; RegGetValueW(HKEY_CLASSES_ROOT, key.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, v, &n); return std::wstring(v); };
    ComPtr<IFilter> f; CLSID id; std::wstring handler = value(p.substr(p.find_last_of(L'.')) + L"\\PersistentHandler"), filter = handler.empty() ? L"" : value(L"CLSID\\" + handler + L"\\PersistentAddinsRegistered\\{89BCB740-6119-101A-BCB7-00DD010655AF}");
    ComPtr<IStream> file; if (filter.empty() || FAILED(CLSIDFromString(filter.c_str(), &id)) || FAILED(CoCreateInstance(id, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) || FAILED(SHCreateStreamOnFileEx(p.c_str(), STGM_READ | STGM_SHARE_DENY_NONE, 0, FALSE, nullptr, &file))) return nullptr;
    ComPtr<IInitializeWithStream> a; ComPtr<IPersistStream> b; bool ok = (SUCCEEDED(f.As(&a)) && SUCCEEDED(a->Initialize(file.Get(), STGM_READ))) || (SUCCEEDED(f.As(&b)) && SUCCEEDED(b->Load(file.Get()))); return ok ? f : nullptr;
}
static std::wstring documentText(const std::wstring& p) {
    std::wstring t; auto load = (HRESULT(WINAPI*)(PCWSTR, IUnknown*, void**))(void*)GetProcAddress(LoadLibraryExW(L"query.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), "LoadIFilter"); ComPtr<IFilter> f; if (load && FAILED(load(p.c_str(), nullptr, (void**)f.GetAddressOf()))) f = nullptr; if (!f) f = streamFilter(p); if (!f) return t;
    ULONG fl = 0; if (FAILED(f->Init(IFILTER_INIT_CANON_PARAGRAPHS | IFILTER_INIT_HARD_LINE_BREAKS | IFILTER_INIT_CANON_SPACES, 0, nullptr, &fl))) return t; STAT_CHUNK c; int broken = 0;
    while (t.size() < 1 << 20) {
        HRESULT hr = f->GetChunk(&c); if (hr == (HRESULT)0x80041700) break; if (FAILED(hr)) { if (++broken > 50) break; continue; }      // FILTER_E_END_OF_CHUNKS
        if (!(c.flags & CHUNK_TEXT)) continue; if (!t.empty()) { if (c.breakType == CHUNK_EOP || c.breakType == CHUNK_EOC) { if (t.back() != L'\n') t += L'\n'; } else if (c.breakType != CHUNK_NO_BREAK && !iswspace(t.back())) t += L' '; }
        for (;;) { wchar_t b[2048]; ULONG n = 2047; hr = f->GetText(&n, b); if (FAILED(hr)) break; for (ULONG i = 0; i < n && i < 2047; i++) { wchar_t ch = b[i] == L'\r' || b[i] == 0x2029 || b[i] == L'\v' || b[i] == L'\f' ? L'\n' : b[i]; if (ch >= 32 || ch == L'\n') t += ch; } if (hr == (HRESULT)0x00041709) break; }      // FILTER_S_LAST_TEXT
    }
    return t;
}
static bool isDeck(const std::wstring& p) { size_t d = p.find_last_of(L'.'); if (d == std::wstring::npos) return false; for (const wchar_t* e : {L".pptx", L".ppt", L".pptm", L".ppsx"}) if (!_wcsicmp(p.c_str() + d, e)) return true; return false; }
static void openDeck(const std::wstring& p);
static void scriptChosen();
static std::atomic<int> docRun{0};      // a slow document does not take the place of something newer
static void openDocument(const std::wstring& p) {
    toast(L"Reading the document"); std::thread([](HWND h, std::wstring p, int run) { auto t = new std::wstring; if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) { *t = documentText(p); CoUninitialize(); } if (!PostMessageW(h, WM_APP + 13, run, (LPARAM)t)) delete t; }, A.h, p, ++docRun).detach();
}
static void newScript(const std::wstring& t, const std::wstring& id = L"") { A.path.clear(); library::now = id; setScript(t); newRun(); rehearsal::forget(); library::keep(A.raw, false); scriptChosen(); }      // the one before stays in the library
static void onDocument(std::wstring* p) {
    std::wstring t = std::move(*p); delete p; if (t.find_first_not_of(L" \n") == std::wstring::npos) return toast(L"Windows could not read text from it. Copy the text and paste it");
    finishWrite(); remember(A.slides ? A.ownRaw : A.raw); leaveSlides(false); newScript(t); int min = std::max(1, (int)std::lround(A.words / A.wpm)); wchar_t b[96]; swprintf(b, 96, L"%d words, about %d min to read. Press Write to shorten it", A.words, min); toast(b);
}
static bool openPath(const std::wstring& p, bool reload = false) {
    if (isDeck(p)) { if (!reload) openDeck(p); return false; } if (isDocument(p)) { openDocument(p); return false; }
    std::wstring t; FILETIME ft{}; if (!readFile(p, t, &ft) || t.find(L'\0') != std::wstring::npos) { if (!reload) toast(L"That file has no text this app can read"); return false; }
    if (!reload) ++docRun; leaveSlides(false);
    float keep = reload && A.layoutH > 1 ? A.scroll / A.layoutH : 0; setScript(t); A.scroll = A.target = keep * A.layoutH; A.path = p; A.stamp = ft; A.stampSize = readSize; if (!reload) { library::now.clear(); newRun(); rehearsal::forget(); scriptChosen(); } toast(reload ? L"Script updated from file" : L"Script loaded"); return true;
}
static std::atomic<bool> pasting{false};
static std::atomic<DWORD> pasteErr{0};
static void paste() {      // another program can hold the clipboard for seconds, so it is read on a worker thread
    if (pasting.exchange(true)) return; toast(L"Reading the clipboard"); pasteErr = 0;
    std::thread([](HWND h) {
        auto t = new std::wstring; bool open = false; DWORD err = 0;
        for (int i = 0; i < 20; i++) {
            SetLastError(0);
            if ((open = OpenClipboard(nullptr) != 0)) break;
            err = GetLastError();
            Sleep(50);
        }
        if (open) { if (HANDLE m = GetClipboardData(CF_UNICODETEXT)) if (auto* p = (const wchar_t*)GlobalLock(m)) { t->assign(p, wcsnlen(p, std::min<size_t>(GlobalSize(m) / sizeof(wchar_t), (1 << 20) + 1))); GlobalUnlock(m); } CloseClipboard(); }
        else pasteErr = err;
        pasting = false; if (!PostMessageW(h, WM_APP + 12, open, (LPARAM)t)) delete t;
    }, A.h).detach();
}
static void onPaste(bool open, std::wstring* p) {
    std::wstring t = std::move(*p); delete p; if (!t.empty() && t[0] == 0xFEFF) t.erase(0, 1);      // a mark for programs, not a letter
    if (!open) {
        DWORD err = pasteErr.load();
        A.log.record("warning", "clipboard", "OpenClipboard failed during paste", err);
        return toast(err == ERROR_ACCESS_DENIED ? L"This PC does not let apps read what you copied" : L"The clipboard is busy, try again");
    }
    if (t.find_first_not_of(L" \r\n\t") == std::wstring::npos) return toast(L"Copy some text first, then press paste"); if (t.size() > 1 << 20) return toast(L"That is too much text"); ++docRun;
    if (A.writing) { if (E_deck() && offer(t, false)) return; return insertText(t); }
    const bool kept = keeps(); remember(A.slides ? A.ownRaw : A.raw); leaveSlides(false); newScript(t); toast(L"Pasted " + std::to_wstring(A.words) + L" words" + (kept ? keptToo() : L""));
}

// ---------- recent documents ----------
// The file window of Windows would show up in a shared screen, so the newest documents are listed in this window instead.
struct Doc { std::wstring path, name, where; ULONGLONG when; bool mine = false; };      // mine: points were written for it here
static std::vector<Doc> docs; static bool docsReady = false;
static void findDocs(bool decks) {      // decks: only PowerPoint files
    docsReady = false; docs.clear(); A.fileTop = 0; A.decks = decks;
    std::thread([](HWND h, bool decks, std::wstring kept) {
        auto all = new std::vector<Doc>; { WIN32_FIND_DATAW w; HANDLE n = FindFirstFileW((kept + L"*.txt").c_str(), &w); if (n != INVALID_HANDLE_VALUE) { do if (FILE* f = _wfopen((kept + w.cFileName).c_str(), L"rb")) {      // the files that points were written for come first
            char b[MAX_PATH * 4 + 1]; size_t k = fread(b, 1, sizeof b - 1, f); fclose(f); b[k] = 0; char* s = !strncmp(b, "\xEF\xBB\xBF", 3) ? b + 3 : b; s[strcspn(s, "\r\n")] = 0; wchar_t p[MAX_PATH * 4]; if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, p, MAX_PATH * 4) || p[0] == 0 || p[1] != L':') continue;
            const std::wstring path = p; if ((decks && !isDeck(path)) || GetDriveTypeW(path.substr(0, 3).c_str()) != DRIVE_FIXED || GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) continue; all->push_back({path, path.substr(path.find_last_of(L'\\') + 1), L"Has your points", (ULONGLONG)w.ftLastWriteTime.dwHighDateTime << 32 | w.ftLastWriteTime.dwLowDateTime, true}); } while (FindNextFileW(n, &w)); FindClose(n); } }
        const size_t mine = all->size(); const struct { const KNOWNFOLDERID* id; const wchar_t* name; } from[] = {{&FOLDERID_Documents, L"Documents"}, {&FOLDERID_Desktop, L"Desktop"}, {&FOLDERID_Downloads, L"Downloads"}}; auto known = [&](const std::wstring& p) { for (size_t i = 0; i < mine; i++) if (!_wcsicmp((*all)[i].path.c_str(), p.c_str())) return true; return false; };
        for (auto& f : from) {
            PWSTR p = nullptr; if (FAILED(SHGetKnownFolderPath(*f.id, 0, nullptr, &p))) { CoTaskMemFree(p); continue; } std::wstring dir = p; CoTaskMemFree(p);
            WIN32_FIND_DATAW w; HANDLE n = FindFirstFileW((dir + L"\\*").c_str(), &w); if (n == INVALID_HANDLE_VALUE) continue;
            do {
                std::wstring name = w.cFileName; size_t dot = name.find_last_of(L'.'); if (w.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN) || dot == std::wstring::npos || name[0] == L'~') continue;
                if (isDeck(name) || (!decks && (isDocument(name) || !_wcsicmp(name.c_str() + dot, L".txt") || !_wcsicmp(name.c_str() + dot, L".md"))) && !known(dir + L"\\" + name)) all->push_back({dir + L"\\" + name, name, f.name, (ULONGLONG)w.ftLastWriteTime.dwHighDateTime << 32 | w.ftLastWriteTime.dwLowDateTime});
            } while (FindNextFileW(n, &w)); FindClose(n);
        }
        std::sort(all->begin(), all->end(), [](const Doc& a, const Doc& b) { return a.mine != b.mine ? a.mine : a.when > b.when; }); if (all->size() > FILE31 - FILE0 + 1) all->resize(FILE31 - FILE0 + 1);
        if (!PostMessageW(h, WM_APP + 18, decks, (LPARAM)all)) delete all;
    }, A.h, decks, dataDir() + L"\\decks\\").detach();
}
static bool endsIn(const std::wstring& p, std::initializer_list<const wchar_t*> all) { size_t k = p.find_last_of(L"./\\"); if (k == std::wstring::npos) return false; for (auto e : all) if (!_wcsicmp(p.c_str() + k, e)) return true; return false; }
static void showPages(const std::wstring& p, bool open);
// The one way in: whatever is chosen opens in the app it belongs to, and there is a place to write for each slide or page of it. Only plain text is taken as the script itself.
static void showFile(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str()); if (a == INVALID_FILE_ATTRIBUTES) return toast(L"That file is not there any more"); if (a & FILE_ATTRIBUTE_DIRECTORY) return toast(L"That is a folder. Choose a file in it");
    finishWrite(); if (endsIn(p, {L".txt", L".md"})) { remember(A.slides ? A.ownRaw : A.raw); if (openPath(p)) toast(L"This text is your script now. Press play when you are ready"); return; }
    if (files::harmless(p).empty()) return toast(L"This kind of file is not opened from here. Choose another one");
    CLSID id; if (isDeck(p) && SUCCEEDED(CLSIDFromProgID(L"PowerPoint.Application", &id))) openDeck(p); else showPages(p, true);
}
static std::atomic<bool> choosing{false};
static void chooseFile() {      // the file window of Windows, always kept out of captures, also while this window is a normal one. Where that cannot be done, the list in this window takes its place
    if (choosing.exchange(true)) return; A.toastEnd = 0; std::thread([](HWND h, bool hide) {
        auto r = new files::Picked;
#ifdef CAPTURE_CONTROL
        wchar_t t[MAX_PATH]; if (GetEnvironmentVariableW(L"TELEPROMPTER_PICK", t, MAX_PATH)) r->path = t; else      // the tests choose without a person
#endif
        *r = files::choose(h, hide); choosing = false; if (!PostMessageW(h, WM_APP + 25, 0, (LPARAM)r)) delete r;
    }, A.h, !showInCaptures).detach();
}
static void onPicked(files::Picked* r) { std::wstring p = r->path; const bool list = r->failed; delete r; A.dirty = true; if (list) { A.panel = OPENFILE; findDocs(false); } else if (!p.empty()) showFile(p); }
static void scriptChosen() { if (A.panel == SCRIPT || A.panel == OPENFILE || A.panel == LIBRARY || A.panel == KEYS || A.panel == RUN) A.panel = NONE; }      // the words are there: make room for them
static bool keeps() { const std::wstring& t = A.slides ? A.ownRaw : A.raw; return (A.slides ? A.ownPath : A.path).empty() && !library::blank(t) && t != SAMPLE; }      // there is a script that the library holds
static const wchar_t* keptToo() { return L". The one before is under File, My scripts"; }
static bool isOpen(const library::Item& i) { return !A.slides && A.path.empty() && i.id == library::now; }
static bool otherScripts() { for (auto& i : library::all) if (!isOpen(i)) return true; return false; }
static void openScript(size_t n) {
    if (n >= library::all.size()) return; const library::Item i = library::all[n]; if (isOpen(i)) { scriptChosen(); return; }
    ++docRun; remember(A.slides ? A.ownRaw : A.raw); leaveSlides(false); newScript(i.text, i.id); toast(i.title.empty() ? std::wstring(L"Script opened") : L"Opened " + i.title);
}
static void beginWrite(int slide);
static void startScript() { ++docRun; remember(A.slides ? A.ownRaw : A.raw); leaveSlides(false); newScript(SAMPLE); beginWrite(0); }      // an empty page
static void dropScript(int n) {      // the first press asks, the second one deletes
    const ULONGLONG now = GetTickCount64(); if (library::armed != n || now - library::armedAt > 5000) { library::armed = n; library::armedAt = now; SetTimer(A.h, 4, 5050, nullptr); return; }
    if (now - library::armedAt < GetDoubleClickTime() + 200) return;      // a double click is not an answer
    library::remove(n); toast(L"Script deleted");
}

// ---------- settings ----------
static RECT usualRect() {      // where the window is when it is neither minimized nor maximized
    RECT r{}; GetWindowRect(A.h, &r); if (!IsIconic(A.h) && !IsZoomed(A.h)) return r;
    WINDOWPLACEMENT p{sizeof p}; MONITORINFO mi{sizeof mi}; if (!GetWindowPlacement(A.h, &p)) return r; r = p.rcNormalPosition;
    if (GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi) && !(GetWindowLongPtrW(A.h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) OffsetRect(&r, mi.rcWork.left - mi.rcMonitor.left, mi.rcWork.top - mi.rcMonitor.top);      // counted from the work area
    return r;
}
static void save() {
    if (A.writing) commit();
    RECT r = usualRect(); wchar_t b[128]; Settings all; auto put = [&](const wchar_t* k, const wchar_t* v) { all.emplace_back(k, v); };
    swprintf(b, 128, L"%ld %ld %ld %ld", r.left, r.top, r.right - r.left, r.bottom - r.top); put(L"rect", b);
    swprintf(b, 128, L"%d", (int)A.size); put(L"size", b); swprintf(b, 128, L"%d", (int)std::lround(A.alpha * 100)); put(L"opacity", b); swprintf(b, 128, L"%d", (int)std::lround(A.glass * 100)); put(L"glass", b); swprintf(b, 128, L"%d", (int)A.wpm); put(L"wpm", b);
    const struct { const wchar_t* k; int v; } more[] = {
        {L"margin", (int)A.margin}, {L"length", (int)A.length}, {L"align", A.align}, {L"ink", A.inkId},
        {L"paper", A.paperId}, {L"mirror", A.mirror}, {L"flip", A.flip}, {L"countdown", A.countdown},
        {L"meter", A.meter}, {L"mode", (int)(A.open && A.mode == compat::MODE_STANDARD_WIN ? A.openFrom : A.mode)}, {L"topmost", A.open ? A.openTop : A.alwaysOnTop},
        {L"hotkeys", A.globalHotkeys}, {L"pauseonblur", A.pauseOnFocusLoss}, {L"callapps", A.identifyCallApps}, {L"voiceallowed", A.allowSpeech}, {L"hidetold", A.hideTold}, {L"tall", (int)A.tall}, {L"modebefore", A.modeBefore}, {L"design", 2}
    };
    for (auto& m : more) { swprintf(b, 128, L"%d", m.v); put(m.k, b); }
    put(L"mic", A.micId.c_str()); put(L"file", (A.slides ? A.ownPath : A.path).c_str());
    { std::unique_lock<std::mutex> l(disk.m); disk.next = std::move(all); diskWork(l); }
    library::keep(A.slides ? A.ownRaw : A.raw, !(A.slides ? A.ownPath : A.path).empty());
}

// ---------- capture protection ----------
static void syncDiagSnapshot();
static void protect() {
    compat::AffinityResult r = compat::applyStrictCaptureExclusion(A.h, shown());
    bool wasOk = A.flagOk;
    A.osSupported = r.osSupported;
    A.dwmComposing = r.dwmComposing;
    A.affinityVal = r.actual;
    A.affinityErr = r.lastError;
    A.flagOk = r.verified;
    if (!shown() && !A.flagOk) {
        A.playing = false;
        A.log.record("error", "capture_affinity",
            !r.osSupported ? "OS build < 19041 does not support WDA_EXCLUDEFROMCAPTURE"
            : !r.dwmComposing ? "DWM composition disabled; capture exclusion unavailable"
            : "SetWindowDisplayAffinity/GetWindowDisplayAffinity verification failed",
            r.lastError);
    } else if (!wasOk && A.flagOk) {
        A.log.record("recovery", "capture_affinity", "WDA_EXCLUDEFROMCAPTURE established and verified");
    }
    syncDiagSnapshot();
}
static const D2D1_COLOR_F DOTS[3][2] = {{{.60f, .64f, .70f, 1}, {.52f, .56f, .62f, 1}}, {{.24f, .86f, .60f, 1}, {.20f, .76f, .52f, 1}}, {{1, .36f, .34f, 1}, {.88f, .28f, .26f, 1}}};
static void checkCapture() {
    LARGE_INTEGER tc0, tc1; QueryPerformanceCounter(&tc0); const Shield before = A.shield;
    // Re-verify affinity from OS on every poll in case DWM or external state reset it, even if the dot is covered.
    if (!shown()) {
        DWORD cur = 0;
        bool okAff = GetWindowDisplayAffinity(A.h, &cur) != FALSE;
        bool compNow = compat::isDwmComposing();
        if (!okAff || cur != WDA_EXCLUDEFROMCAPTURE || !compNow) {
            A.affinityVal = cur;
            A.dwmComposing = compNow;
            A.flagOk = false;
            A.playing = false;
            A.log.record("warning", "capture_affinity", "Display affinity or DWM changed; re-applying exclusion", GetLastError());
            protect();
        }
    }
    // The status dot alternates between two shades. Seeing the current shade in a screen capture twice running means this window is being captured.
    if (!A.hidden) {
        POINT p{(LONG)std::lround((A.dot.x + X0()) * A.dpi / 96), (LONG)std::lround(A.dot.y * A.dpi / 96)}; ClientToScreen(A.h, &p);
        if (MonitorFromPoint(p, MONITOR_DEFAULTTONULL)) {
            HDC s = GetDC(nullptr);
            COLORREF c = CLR_INVALID;
            if (s) {
                if (!dotMemDc) dotMemDc = CreateCompatibleDC(s);
                if (!dotBmp) dotBmp = CreateCompatibleBitmap(s, 1, 1);
                if (dotMemDc && dotBmp) {
                    auto o = SelectObject(dotMemDc, dotBmp);
                    if (BitBlt(dotMemDc, 0, 0, 1, 1, s, p.x, p.y, SRCCOPY)) c = GetPixel(dotMemDc, 0, 0);
                    SelectObject(dotMemDc, o);
                }
                ReleaseDC(nullptr, s);
            }
            if (c != CLR_INVALID) {
                auto& d = DOTS[A.shield][A.phase]; auto near8 = [](float f, int v) { return std::abs((int)std::lround(f * 255) - v) <= 7; }; bool match = near8(d.r, GetRValue(c)) && near8(d.g, GetGValue(c)) && near8(d.b, GetBValue(c));
                if (match) { A.seen++; A.unseen = 0; } else { A.unseen++; A.seen = 0; }
                Shield was = A.shield; if (A.seen >= 2) A.shield = VISIBLE; else if (A.unseen >= 2) A.shield = HIDDEN;
                if (was != A.shield) {
                    A.seen = A.unseen = 0;
                    if (A.shield == VISIBLE && !shown()) {
                        A.log.record("warning", "capture_self_check", "Status dot detected in screen capture; blanking script and re-applying affinity");
                        protect(); A.playing = false;
                    } else if (was == VISIBLE && A.shield == HIDDEN) {
                        A.log.record("recovery", "capture_self_check", "Status dot no longer visible in screen capture");
                    }
                }
            }
        }
    }
    A.phase ^= 1; if (A.shield != before) A.dirty = true; else A.dotDirty = true;
    QueryPerformanceCounter(&tc1); A.lastCaptureCheckMs = qpcMs(tc0, tc1);
}
static void setOpen(bool on, unsigned why = 0); static void setHidden(bool on);
static void checkDisplays() {
    LARGE_INTEGER td0, td1; QueryPerformanceCounter(&td0);
    compat::DisplayTopology topo = compat::inspectDisplays(pretendDuplicated);
    int monCnt = std::max(1, (int)topo.monitors.size());
    if (topo.displayConfigStatus != ERROR_SUCCESS) {
        A.log.record("warning", "display", "QueryDisplayConfig returned non-success status", (DWORD)topo.displayConfigStatus);
    }
    static bool begun = false; const bool more = begun && monCnt > A.monitorCount, copied = begun && topo.duplicated && !A.mirrored, linked = begun && topo.remoteSession && !A.remote, alone = !topo.duplicated && A.mirrored; begun = true;
    if (topo.duplicated != A.mirrored || topo.remoteSession != A.remote || monCnt != A.monitorCount) {
        A.mirrored = topo.duplicated;
        A.remote = topo.remoteSession;
        A.monitorCount = monCnt;
        if (A.mirrored || A.remote) {
            A.playing = false;
            A.log.record("warning", "display", A.mirrored ? "Duplicated display detected; script concealed" : "Remote session detected; script concealed");
        } else {
            A.log.record("info", "display", "Display topology updated cleanly");
        }
        A.dirty = true;
    }
    if (A.open && (more || copied || linked)) setOpen(false, watch::SCREEN);      // a projector or a television: what is here may now be on a wall
    if (copied && !A.hidden) { setHidden(true); A.gone = A.hidden; }      // the room sees this screen as it is, also a window that captures leave out
    if (alone && A.gone) { setHidden(false); toast(L"Back again. It stepped aside while your screen was duplicated"); }
    QueryPerformanceCounter(&td1); A.lastDisplayPollMs = qpcMs(td0, td1);
    syncDiagSnapshot();
}

// ---------- following the voice ----------
// The microphone is read only while this is on. Nothing is stored or sent. With the recognizer that ships with Windows the
// script follows the words; without one, or in a language it does not know, it moves while somebody speaks.
static std::atomic<bool> speaking{false}, listening{false}, waking{false};      // waking: the recognizer is still being loaded
static std::atomic<float> micLevel{-100}; static std::atomic<int> micRun{0}, scriptRun{0}, viewRun{0}; static voice::SpeechGate testGate;
static std::mutex wordLock; static std::vector<std::wstring> wordList;      // the words in view and a little more, for the listening thread
#ifdef CAPTURE_CONTROL
static std::atomic<bool> testGo{false}; static std::atomic<ULONGLONG> testStart{0};
#endif
static struct { voice::Follower f; std::vector<UINT32> pos; std::vector<float> y; float line = 0, self = 0, rate = 2, since = 0, quiet = 0; int said = 0, skip = 0, given = 0, givenTo = 0; bool english = true; std::wstring heard; std::vector<char> said_; std::vector<int> phrase; int fresh0 = 0, fresh1 = 0; float freshFor = 0; } V;      // self: where following put the script last; since: seconds of speech after the last known place; given: the words that the recognizer listens for
static bool readable(const std::vector<std::wstring>& w) {      // the recognizer knows English. In another language the script moves while somebody speaks
    static const std::wstring COMMON = L" the and to of a in is we you i for it on that this with our are be was were will your my have has not at by from as "; int common = 0, other = 0;
    for (auto& x : w) { if (COMMON.find(L' ' + x + L' ') != std::wstring::npos) common++; if (std::any_of(x.begin(), x.end(), [](wchar_t c) { return c > 0x24F; })) other++; }
    return w.empty() || (other * 3 < (int)w.size() && (w.size() < 60 || common * 20 >= (int)w.size()));
}

static float slideEnd();
static void collectWords() {      // titles and cues are not read out, so they are not listened for
    std::vector<std::wstring> w; V.pos.clear(); V.y.clear(); size_t r = 0;
    for (UINT32 i = 0; i < A.text.size() && w.size() < 6000;) {
        while (r < A.ranges.size() && A.ranges[r].pos + A.ranges[r].len <= i) r++;
        if (r < A.ranges.size() && A.ranges[r].pos <= i && A.ranges[r].kind != DOTS_) { i = A.ranges[r].pos + A.ranges[r].len; continue; }
        UINT32 e = i; while (e < A.text.size() && !voice::between(A.text[e])) e++;
        voice::addWord(A.text.substr(i, e - i), w); V.pos.resize(w.size(), i); i = std::max(e, i + 1);
    }
    V.said_.assign(w.size(), 0); V.fresh0 = V.fresh1 = 0; V.phrase.assign(w.size(), 0); gradScriptDirty = true;
    std::vector<char> ends(w.size(), 0);      // how strongly the text pauses after each word: 2 at a full stop or a new line, 1 at a comma
    for (size_t i = 0; i < w.size(); i++) {
        if (i + 1 == w.size()) { ends[i] = 2; break; } if (V.pos[i + 1] == V.pos[i]) continue; UINT32 e = V.pos[i]; while (e < V.pos[i + 1] && !voice::between(A.text[e])) e++; const wchar_t c = e ? A.text[e - 1] : 0;
        ends[i] = (c && wcschr(L".?!:;\"\u201d\u2026", c)) || A.text.substr(e, V.pos[i + 1] - e).find(L'\n') != std::wstring::npos ? 2 : c == L',' || c == L')' ? 1 : 0;
    }
    for (size_t a = 0; a < w.size();) {      // the script in phrases, the way people take it in: up to a pause, or about seven words, and never with a word or two left over
        size_t b = a, stop = a; while (stop < w.size() - 1 && ends[stop] < 2) stop++; const size_t left = stop - a + 1;
        if (left <= 9) b = stop; else { b = a + (left < 14 ? left / 2 : 7) - 1; for (size_t k = a + 2; k < a + 9; k++) if (ends[k] == 1 && stop - k >= 3) { b = k; break; } } while (b + 1 < w.size() && V.pos[b + 1] == V.pos[b]) b++;
        for (size_t k = a; k <= b; k++) V.phrase[k] = (int)a; a = b + 1;
    }
    V.english = readable(w); V.given = 0; V.givenTo = (int)std::min<size_t>(w.size(), 400); { std::lock_guard<std::mutex> l(wordLock); wordList.assign(w.begin(), w.begin() + V.givenTo); } V.f.reset(std::move(w)); V.f.opens.assign(ends.size(), 1); for (size_t i = 1; i < ends.size(); i++) V.f.opens[i] = ends[i - 1] == 2; V.heard.clear(); V.self = -1; V.rate = A.wpm / 60; V.since = V.quiet = 0; V.said = V.skip = 0; scriptRun++;
}
static void listenThread(int run, HWND h, ComPtr<voice::Pipe> pipe) {
#ifdef CAPTURE_CONTROL
    if (GetEnvironmentVariableW(L"TELEPROMPTER_NOWORDS", nullptr, 0)) return;      // to compare with following by loudness alone
#endif
    if (!A.allowSpeech) { A.log.record("info", "speech", "On-device SAPI speech recognition disabled by configuration; using loudness gate"); return; }
#ifdef OWN_EAR
    static std::mutex& one = *new std::mutex; if (micRun == run) waking = true;      // one recognizer at a time: each loads the whole model, and voice can be switched off and on faster than one starts
    { std::lock_guard<std::mutex> only(one); if (micRun != run) return; ear::Ear e; const bool ok = e.start(dataDir() + L"\\recognizer"); if (micRun == run) { waking = false; listening = ok; }
      if (ok) {
        short x[voice::RATE / 10]; ULONG got = 0; while (micRun == run && pipe->Read(x, sizeof x, &got) == S_OK) e.feed(x, voice::RATE / 10, [&](const voice::Heard& w) { auto m = new voice::Heard(w); if (!PostMessageW(h, WM_APP + 14, MAKEWPARAM(run, scriptRun), (LPARAM)m)) delete m; });
        if (micRun == run) listening = false; return;
      }
      A.log.record("warning", "speech", "The built-in recognizer could not start; trying the one in Windows"); }
#endif
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    { voice::Listener l; int seen = -1, view = -1; HRESULT startHr = l.start(pipe.Get());
      if (FAILED(startHr)) { A.log.record("warning", "speech", "SAPI recognizer unavailable; falling back to loudness gate", 0, startHr); }
      else for (bool on = true; on && micRun == run;) {
        if (int now = scriptRun, part = viewRun; now != seen || part != view) { std::vector<std::wstring> w; { std::lock_guard<std::mutex> g(wordLock); w = wordList; } bool ok = !w.empty() && SUCCEEDED(l.listenFor(w)); seen = now; view = part; if (micRun == run) listening = ok; }
        on = l.poll(50, [&](const voice::Heard& x) { auto m = new voice::Heard(x); if (!PostMessageW(h, WM_APP + 14, MAKEWPARAM(run, seen), (LPARAM)m)) delete m; }); if (on && listening && micRun == run) l.wake(speaking);
    } if (micRun == run) listening = false; }
    CoUninitialize();
}
static mic::Meter meter; static std::mutex micLock; static mic::Scan mics; static std::wstring micChosen; static int micReady = -1; static std::atomic<bool> micNudge{false}; static std::atomic<HRESULT> micError{S_FALSE};      // S_FALSE until sound arrives
static const HRESULT NO_MIC = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
static bool micOn() { return A.meter || A.voice; }
static bool heardBlock(voice::SpeechGate& gate, const short* block) { bool on = gate.feed(block); meter.feed(block, voice::RATE / 50, on); return on; }
// Keeps the list of microphones up to date twice a second while one is in use, so that a headset that is plugged in, a call that
// starts and the mute key all show by themselves.
static void watchMics(int run) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); { ComPtr<IMMDeviceEnumerator> en; CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en));
    while (micRun == run) {
        std::wstring chosen; { std::lock_guard<std::mutex> l(micLock); chosen = micChosen; } mic::Scan s;
#ifdef CAPTURE_CONTROL
        wchar_t f[MAX_PATH]; std::wstring t; if (GetEnvironmentVariableW(L"TELEPROMPTER_MICS", f, MAX_PATH)) {      // the tests describe microphones in a file: name|app that uses it|default|muted
            readFile(f, t, nullptr); for (size_t a = 0; a < t.size();) { size_t e = std::min(t.find(L'\n', a), t.size()); std::wstring l = t.substr(a, e - a), v[4]; a = e + 1; int k = 0; for (wchar_t c : l) if (c == L'|') k = std::min(k + 1, 3); else if (c != L'\r') v[k] += c; if (v[0].empty()) continue; if (!v[1].empty()) s.call = (int)s.all.size(); s.all.push_back({v[0], v[0], v[1], v[2] == L"1", v[3] == L"1"}); }
            mic::choose(s, chosen);
        } else
#endif
        if (en) s = mic::scan(en.Get(), chosen, A.identifyCallApps);
        if (s.accessDenied > 0) A.log.record("warning", "mic", "OpenProcess denied for one or more audio session processes", ERROR_ACCESS_DENIED);
        { std::lock_guard<std::mutex> l(micLock); if (micRun == run && chosen == micChosen) { mics = std::move(s); micReady = run; } } A.dirty = true;
        for (int i = 0; i < 25 && micRun == run && !micNudge; i++) Sleep(20);
        micNudge = false;
    } } CoUninitialize();
}
// Reads one microphone until something else is wanted (S_OK) or it fails.
static HRESULT record(int run, const std::wstring& id, const std::function<void(const short*, UINT32)>& take, const std::function<void()>& started) {
    HRESULT hr; ComPtr<IMMDeviceEnumerator> en; ComPtr<IMMDevice> dev; ComPtr<IAudioClient> ac; ComPtr<IAudioClient2> ac2; ComPtr<IAudioCaptureClient> cc; WAVEFORMATEX f{WAVE_FORMAT_PCM, 1, voice::RATE, voice::RATE * 2, 2, 16, 0};
    if (FAILED(hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en))) || FAILED(hr = en->GetDevice(id.c_str(), &dev)) || FAILED(hr = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)ac.GetAddressOf()))) return hr;      // opened by name, so Windows does not take this for a second call and turn other sound down
    if (SUCCEEDED(ac.As(&ac2))) { AudioClientProperties p{}; p.cbSize = sizeof p; p.eCategory = AudioCategory_Speech; ac2->SetClientProperties(&p); }
    if (FAILED(hr = ac->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 5000000, 0, &f, nullptr)) || FAILED(hr = ac->GetService(__uuidof(IAudioCaptureClient), (void**)cc.GetAddressOf())) || FAILED(hr = ac->Start())) return hr;
    started(); ULONGLONG last = GetTickCount64();
    while (micRun == run) {
        { std::lock_guard<std::mutex> l(micLock); if (mics.target != id) break; }
        UINT32 packet = 0; if (FAILED(hr = cc->GetNextPacketSize(&packet))) break;
        if (!packet) { if (GetTickCount64() - last > 200) { take(nullptr, voice::RATE / 50); last += 20; } Sleep(10); continue; }      // some devices send nothing at all while it is quiet
        BYTE* d; UINT32 frames; DWORD fl; if (FAILED(hr = cc->GetBuffer(&d, &frames, &fl, nullptr, nullptr))) break;
        take(fl & AUDCLNT_BUFFERFLAGS_SILENT ? nullptr : (const short*)d, frames); cc->ReleaseBuffer(frames); last = GetTickCount64();
    }
    ac->Stop(); return hr;
}
static void micThread(int run, HWND h, bool words) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); ComPtr<voice::Pipe> pipe; if (words) { pipe.Attach(new voice::Pipe); std::thread(listenThread, run, h, pipe).detach(); }
    voice::SpeechGate gate; voice::Leveller level; short block[voice::RATE / 50]; int n = 0;
    auto take = [&](const short* d, UINT32 frames) { for (UINT32 i = 0; i < frames; i++) { block[n++] = d ? d[i] : 0; if (n == voice::RATE / 50) { n = 0; if (micRun != run) return; speaking = heardBlock(gate, block); micLevel = gate.level; if (pipe) { level.feed(block, voice::RATE / 50, speaking); pipe->write(block, voice::RATE / 50); } } } };
#ifdef CAPTURE_CONTROL
    wchar_t file[MAX_PATH]; if (GetEnvironmentVariableW(L"TELEPROMPTER_WAV", file, MAX_PATH)) {      // the tests play a recording in place of the microphone
        std::vector<short> x; if (FILE* f = _wfopen(file, L"rb")) { short b[4096]; size_t k; fseek(f, 44, SEEK_SET); while ((k = fread(b, 2, 4096, f)) > 0) x.insert(x.end(), b, b + k); fclose(f); }
        micError = S_OK; while (micRun == run && !testGo) { take(nullptr, 320); Sleep(20); }
        ULONGLONG t0 = GetTickCount64(); testStart = t0; for (size_t i = 0; micRun == run; i += 320) { if (i + 320 <= x.size()) take(&x[i], 320); else take(nullptr, 320); while (GetTickCount64() < t0 + i / 16) Sleep(1); }
        if (pipe) pipe->close(); CoUninitialize(); return;
    }
#endif
    bool worked = false; ULONGLONG lost = 0;
    while (micRun == run) {
        std::wstring id; bool ready; { std::lock_guard<std::mutex> l(micLock); id = mics.target; ready = micReady == run; } if (!ready) { Sleep(10); continue; }
        HRESULT hr = id.empty() ? NO_MIC : record(run, id, take, [&] { meter.reset(); gate = voice::SpeechGate(); level = voice::Leveller(); n = 0; worked = true; lost = 0; micError = S_OK; });
        if (micRun != run) break;
        speaking = false; if (SUCCEEDED(hr)) { micError = S_FALSE; continue; }      // another microphone was picked
        micError = hr; ULONGLONG now = GetTickCount64(); if (!lost) lost = now;
        if (words && (!worked || now - lost > 3000)) { PostMessageW(h, WM_APP + 11, run, hr); break; }      // a headset that was pulled out has a moment to be replaced by the next microphone
        if (lost == now) micNudge = true; Sleep(200);
    }
    if (pipe) pipe->close(); CoUninitialize();
}
static void startMic() {      // or stop it, when nothing needs it
    speaking = listening = waking = false; int run = ++micRun; micError = S_FALSE; meter.reset(); { std::lock_guard<std::mutex> l(micLock); micChosen = A.micId; }
    if (!micOn()) return;
#ifdef CAPTURE_CONTROL
    if (A.test && GetEnvironmentVariableW(L"TELEPROMPTER_MICS", nullptr, 0)) { micError = S_OK; std::thread(watchMics, run).detach(); return; }
#endif
    if (A.test && GetEnvironmentVariableW(L"TELEPROMPTER_NOMIC", nullptr, 0)) { micError = S_OK; return; }
    std::thread(watchMics, run).detach(); std::thread(micThread, run, A.h, A.voice).detach();
}
static void setVoice(bool on) { A.voice = on; if (on) collectWords(); startMic(); toast(!on ? L"Steady scrolling" : A.playing ? L"Read any line you can see, and the script follows" : L"Press play, then read any line you can see"); }
static void setMeter(bool on) { if (on == A.meter) return; bool was = micOn(); A.meter = on; if (micOn() != was) startMic(); if (!on && A.panel == MIC) A.panel = NONE; save(); A.dirty = true; }
static void pickMic(int i) { std::wstring id; { std::lock_guard<std::mutex> l(micLock); if (i > (int)mics.all.size()) return; if (i) id = mics.all[i - 1].id; micChosen = id; mic::choose(mics, id); } A.micId = id; micNudge = true; save(); A.dirty = true; }

// What the wave means, in words. Colour alone would not do.
enum Verdict { STARTING, BLOCKED, NOMIC, BUSY, MUTED, DEAD, CLIPPED, FAINT, HEARS, QUIET };
struct Says { Verdict v; std::wstring head, more; bool other; };      // other: a call records from a different microphone than the one shown
static Says micSays() {
    mic::Scan s; { std::lock_guard<std::mutex> l(micLock); s = mics; } ULONGLONG now = GetTickCount64(), spoke = meter.lastSpeech(); HRESULT e = micError; const mic::Device *u = s.use >= 0 ? &s.all[s.use] : nullptr, *c = s.call >= 0 ? &s.all[s.call] : nullptr; Says r; r.other = c && s.call != s.use;
    auto is = [&](Verdict v, const wchar_t* head, const wchar_t* more) { r.v = v; r.head = head; r.more = more; };
    if (e == E_ACCESSDENIED) is(BLOCKED, L"Windows is blocking the microphone", L"Allow it in Settings, Privacy & security, Microphone");
    else if (e == NO_MIC) is(NOMIC, L"No microphone found", L"Plug one in and it shows up here");
    else if (FAILED(e)) is(BUSY, L"This microphone does not open", L"Another app may have it to itself. Trying again");
    else if (u && u->muted) is(MUTED, L"Muted in Windows", L"No app can hear you until you unmute it");
    else if (e == S_FALSE || now - meter.since() < 300) is(STARTING, L"Starting the microphone", L"");
    else if (now - std::max(meter.lastSound(), meter.since()) > 2000) is(DEAD, L"No sound at all", L"Say something, or check the mute switch on it");
    else if (meter.lastClip() && now - meter.lastClip() < 2500) is(CLIPPED, L"Too loud, you sound distorted", L"Move back, or turn the microphone down");
    else if (spoke && now - spoke < 1500 && meter.voiceLevel() < mic::Meter::FAINT) is(FAINT, L"You are very quiet", L"Move closer, or turn the microphone up");
    else if (spoke && now - spoke < 700) is(HEARS, L"The microphone hears you", L"");
    else if (spoke) { int t = (int)((now - spoke) / 1000); wchar_t b[48]; if (t < 60) swprintf(b, 48, L"Heard you %d s ago", std::max(1, t)); else swprintf(b, 48, L"Heard you %d min ago", t / 60); is(QUIET, b, L""); }
    else is(QUIET, L"Say something to test it", L"");
    if (r.other) r.more = c->by + L" uses another one: " + c->name; else if (r.more.empty() && s.missing) r.more = L"The one you picked is not connected"; else if (r.more.empty() && c) r.more = c->by + L" uses this one. Check its mute button too"; else if (r.more.empty() && u) r.more = L"No call is using a microphone now";
    return r;
}
static bool wrong(Verdict v) { return v >= BLOCKED && v <= FAINT; }
static void syncDiagSnapshot() {
    diag::Snapshot s;
    s.osVersion = diag::Logger::narrow(A.osVersionStr);
    s.testId = diag::Logger::narrow(A.testId);
    s.elevated = A.elevated;
    s.dwmComposing = A.dwmComposing;
    s.remoteSession = A.remote;
    s.displayDuplicated = A.mirrored;
    s.monitorCount = A.monitorCount;
    s.dpi = A.dpi;
    s.graphicsBackend = diag::Logger::narrow(A.gfxBackend);
    s.dxgiAdapter = diag::Logger::narrow(A.dxgiAdapter);
    s.dxgiAdapterCount = A.dxgiAdapterCount;
    s.dxgiSoftwareAdapter = A.dxgiSoftwareAdapter;
    s.presentationMode = diag::Logger::narrow(compat::modeName(A.mode));
    s.alwaysOnTop = A.alwaysOnTop;
    s.displayAffinity = A.affinityVal;
    s.captureFlagVerified = A.flagOk;
    s.captureSelfCheckVisible = (A.shield == VISIBLE);
    s.globalHotkeysEnabled = A.globalHotkeys;
    s.hotkeysRegistered = A.hkOk;
    s.hotkeysFailed = A.hkFail;
    s.lastHotkeyError = A.lastHkErr;
    s.micActive = A.meter || A.voice;
    if (s.micActive) {
        Says q = micSays();
        s.micVerdict = diag::Logger::narrow(q.head);
    } else {
        s.micVerdict = "off";
    }
    s.lastFrameRenderMs = A.lastFrameRenderMs;
    s.lastCaptureCheckMs = A.lastCaptureCheckMs;
    s.lastDisplayPollMs = A.lastDisplayPollMs;
    A.log.updateSnapshot(s);
}

// With a recognizer the words lead, and only the words: when nothing that can be seen fits what is said, the script stays where
// it is. Without one, or in a language that it does not know, the script moves while somebody speaks.
static bool byWords() { return A.voice && (listening || waking) && !V.pos.empty() && V.english; }
static void wordRows() {      // where each word is, going down evenly within a line so that the script glides and does not jump
    size_t n = V.pos.size(); if (V.y.size() == n) return; V.y.resize(n); for (size_t i = 0; i < n; i++) V.y[i] = posY(V.pos[i]); V.line = A.size * 1.42f;
    for (size_t a = 0, b; a < n; a = b) { for (b = a + 1; b < n && std::fabs(V.y[b] - V.y[a]) < 1; b++) {} float top = V.y[a]; for (size_t k = a; k < b; k++) V.y[k] = top + V.line * (k - a) / (b - a); }
}
static int wordAtTop() { wordRows(); return (int)(std::upper_bound(V.y.begin(), V.y.end(), A.target + .5f) - V.y.begin()); }      // for the tests: how many words are above the reading line
static std::vector<std::pair<float, int>> chapters; static bool chaptersRead = false;      // where each section starts, as a part of the whole
static void rowsChanged() { V.y.clear(); chaptersRead = false; }
static void takePlace() {      // after a click, a shortcut or a new slide, go on from there and forget the words said before
    wordRows(); if (std::fabs(A.target - V.self) <= 1) return; V.f.moveTo((int)(std::lower_bound(V.y.begin(), V.y.end(), A.target - 1) - V.y.begin())); V.self = A.target; V.since = 0; V.skip = V.said; std::fill(V.said_.begin() + std::min<size_t>(V.f.at, V.said_.size()), V.said_.end(), 0); V.fresh0 = V.fresh1 = 0; gradScriptDirty = true;
}
static std::pair<int, int> inView() {      // the words that can be seen now, and the last few sentences said, for somebody who stumbles and says one again after it moved off the top
    const float up = A.textY - A.area.top, down = A.area.bottom - A.textY; const int n = (int)V.y.size(); auto row = [](float y) { return (int)(std::lower_bound(V.y.begin(), V.y.end(), y) - V.y.begin()); };
    int from = row(A.scroll - up + V.line * .3f), to = row(A.scroll + down - V.line * .6f); from = std::max(0, std::min(from, V.f.at - 40)); to = std::min(n, std::max(to, V.f.at + 12));      // a low window shows a line or two; the next words always count
    if (A.slides && A.slide) { auto in = [](size_t s) { return s < A.sections.size() ? (int)(std::lower_bound(V.pos.begin(), V.pos.end(), A.sections[s].pos) - V.pos.begin()) : (int)V.pos.size(); }; from = std::max(from, in(A.slide - 1)); to = std::min(to, in(A.slide)); }
    return {from, std::max(from, to)};
}
static void giveWords(bool pause) {      // tells the recognizer which words to expect. New words hold it up until the end of the phrase, so they come in a pause, and far more than can be seen. A short script is given whole
    if (V.pos.empty()) return; wordRows(); auto v = inView(); const int n = (int)V.pos.size(); const bool lost = !V.givenTo || v.first < V.given || v.second > V.givenTo, soon = V.givenTo < n && v.second + 100 > V.givenTo;
    if (!lost && !(pause && soon)) return;
    V.given = n <= 400 ? 0 : std::max(0, v.first - 60); V.givenTo = n <= 400 ? n : std::min(n, v.second + 300); { std::lock_guard<std::mutex> l(wordLock); wordList.assign(V.f.words.begin() + V.given, V.f.words.begin() + V.givenTo); } viewRun++;
}
static void onHeard(const voice::Heard& all) {
    voice::Heard h = all; int n = (int)h.words.size(); if (n < V.skip) V.skip = 0; h.words.erase(h.words.begin(), h.words.begin() + V.skip); V.said = h.final ? 0 : n; if (h.final) V.skip = 0;
    if (!h.words.empty()) { V.heard.clear(); for (size_t i = h.words.size() - std::min<size_t>(6, h.words.size()); i < h.words.size(); i++) V.heard += (V.heard.empty() ? L"" : L" ") + h.words[i]; }
    if (!A.voice || !A.playing || A.count > 0 || V.pos.empty()) return; takePlace(); const int was = V.f.at; auto v = inView(); const bool found = V.f.hear(h, v.first, v.second); giveWords(h.final); if (!found) return;
    for (int i = V.fresh0; i < V.fresh1; i++) V.said_[i] = 2; if (V.f.at < was) std::fill(V.said_.begin() + V.f.first, V.said_.end(), 0); V.fresh0 = std::max(0, V.f.first); V.fresh1 = V.f.at; while (V.fresh0 < V.fresh1 && V.said_[V.fresh0]) V.fresh0++; for (int i = V.fresh0; i < V.fresh1; i++) V.said_[i] = 1; V.freshFor = 0; gradScriptDirty = true;      // words that were jumped over stay bright: they have not been said
    int d = V.f.at - was; if (d > 0 && d <= 10 && V.since > .3f) V.rate += (std::clamp(d / V.since, 1.f, 5.f) - V.rate) * std::min(.5f, d * .06f); V.since = 0; V.quiet = 0; A.dirty = true;
}
static bool offScript() { return V.since > 4; }
static float ahead() {      // words said since the last ones that were understood. The recognizer answers about a second late, so the voice is a little further on
    return V.f.hits && !offScript() ? std::min(5.f, V.rate * std::min(V.since + (speaking ? .9f : 0), 2.2f)) : 0;
}
static void followWords(float dt) {
    takePlace(); giveWords(false); if (speaking) { V.since += dt; V.quiet = 0; } else V.quiet += dt; if (!V.f.hits) return;
    const float to = V.f.at + ahead(); int n = (int)V.y.size(), i = std::min((int)to, n - 1); float y;
    if (A.byPoint) { y = 0; UINT32 p = V.pos[std::clamp(V.f.at - 1, 0, n - 1)]; for (auto s : A.stops) if (s <= p) y = posY(s); }
    else y = posY(V.pos[std::min(i + 2, n - 1)]);      // the text stands still while a line is read, and moves up one line as the voice comes to its end, so that the eyes never chase it
    y = std::min(y, slideEnd()); if (y > A.target || A.target - y > V.line * 1.5f) { A.target += (y - A.target) * (1 - std::exp(-dt * (std::fabs(y - A.target) > V.line * 2 ? 5 : 4))); A.dirty = true; } V.self = A.target;
    if (V.f.at >= n && V.quiet > 1.5f && !A.slides) { A.target = A.layoutH; A.playing = false; A.dirty = true; }
}

// ---------- PowerPoint notes ----------
// PowerPoint is only read, and only on a worker thread, so a busy PowerPoint can never freeze the script.
struct Var : VARIANT { Var() { VariantInit(this); } ~Var() { VariantClear(this); } Var(const Var&) = delete; void operator=(const Var&) = delete; };
static thread_local bool noAnswer = false;      // PowerPoint did not answer, which is not the same as an empty answer
static HRESULT heard(HRESULT hr) { if (hr == RPC_E_CALL_REJECTED || hr == RPC_E_SERVERCALL_RETRYLATER || hr == RPC_E_DISCONNECTED || hr == RPC_E_SERVERFAULT || hr == HRESULT_FROM_WIN32(RPC_S_SERVER_UNAVAILABLE) || hr == HRESULT_FROM_WIN32(RPC_S_CALL_FAILED)) noAnswer = true; return hr; }
static HRESULT ask(IDispatch* o, const wchar_t* name, VARIANT* out, int index = 0) {
    if (!o) return E_POINTER; if (noAnswer) return RPC_E_CALL_REJECTED;      // the rest of this round would only wait as well
    LPOLESTR n = const_cast<LPOLESTR>(name); DISPID id; HRESULT hr; for (int i = 0; ((hr = o->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, &id)) == RPC_E_CALL_REJECTED || hr == RPC_E_SERVERCALL_RETRYLATER) && i < 40; i++) Sleep(50); if (FAILED(hr)) return heard(hr);
    VARIANT a; VariantInit(&a); a.vt = VT_I4; a.lVal = index; DISPPARAMS p{index ? &a : nullptr, nullptr, index ? 1u : 0u, 0}; 
    for (int i = 0;; i++) { hr = o->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET | DISPATCH_METHOD, &p, out, nullptr, nullptr); if ((hr != RPC_E_CALL_REJECTED && hr != RPC_E_SERVERCALL_RETRYLATER) || i == 40) return heard(hr); Sleep(50); }      // PowerPoint refuses calls while it is busy
}
static ComPtr<IDispatch> node(IDispatch* o, const wchar_t* name, int index = 0) { Var v; ComPtr<IDispatch> r; if (SUCCEEDED(ask(o, name, &v, index)) && v.vt == VT_DISPATCH) r = v.pdispVal; return r; }
static int number(IDispatch* o, const wchar_t* name) { Var v, n; return SUCCEEDED(ask(o, name, &v)) && SUCCEEDED(VariantChangeType(&n, &v, 0, VT_I4)) ? n.lVal : 0; }
static std::wstring words(IDispatch* o, const wchar_t* name) { Var v; return SUCCEEDED(ask(o, name, &v)) && v.vt == VT_BSTR && v.bstrVal ? std::wstring(v.bstrVal, SysStringLen(v.bstrVal)) : L""; }
static std::wstring shapeText(IDispatch* shape) { return words(node(node(shape, L"TextFrame").Get(), L"TextRange").Get(), L"Text"); }
static std::wstring slideNotes(IDispatch* slide) {
    { Var v, n; if (SUCCEEDED(ask(slide, L"HasNotesPage", &v)) && SUCCEEDED(VariantChangeType(&n, &v, 0, VT_I4)) && !n.lVal) return L""; }      // only asking for the notes page would add an empty one to the deck
    auto ph = node(node(node(slide, L"NotesPage").Get(), L"Shapes").Get(), L"Placeholders"); int n = number(ph.Get(), L"Count"); std::wstring t;
    for (int i = 1; i <= n; i++) { auto s = node(ph.Get(), L"Item", i); if (number(node(s.Get(), L"PlaceholderFormat").Get(), L"Type") == 2) t = shapeText(s.Get()); }      // 2 is ppPlaceholderBody
    return t;
}
static std::wstring slideTitle(IDispatch* slide) { auto sh = node(slide, L"Shapes"); std::wstring t = number(sh.Get(), L"HasTitle") ? shapeText(node(sh.Get(), L"Title").Get()) : L""; for (auto& c : t) if (c < 32) c = L' '; return t; }
static const wchar_t* NO_NOTES = L"[No notes yet. Click here to add them]";
static std::wstring asScript(int i, const std::wstring& title, std::wstring notes) {
    std::wstring t = L"# " + std::to_wstring(i) + (title.empty() ? L"" : L"   " + title) + L"\n", line; for (auto& c : notes) if (c == L'\r' || c == L'\v') c = L'\n';
    if (notes.find_first_not_of(L" \n\t") == std::wstring::npos) return t + NO_NOTES + L"\n\n";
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
struct Card { int id; std::wstring title, notes, first, body; };      // first: the largest words on a slide that has no title. body: the words on it, as points
struct Deck { int run = 0, slide = 0; DWORD from = 0; bool found = false, fresh = false, live = false, open = false, exact = false; std::wstring name; std::vector<Card> cards; };      // live: a slide show is running. from: the PowerPoint it is open in. open: the deck before this one is still open too
struct Look { int run = 0, id = 0; bool words = false; std::wstring first, body; std::vector<BYTE> px; UINT w = 0, h = 0; };      // what is on one slide: its words, or its picture. id 0: all of them have been read
struct Picture { std::vector<BYTE> px; UINT w = 0, h = 0; ComPtr<ID2D1Bitmap1> b; };
// Points written here belong to the app, not to the deck: PowerPoint is never written to. They are kept by slide ID, so moving a slide moves its points along.
// A slide that was emptied here stays empty; one that was never touched here shows its PowerPoint notes.
static struct { std::wstring name; DWORD from = 0; std::vector<Card> cards; std::map<int, std::wstring> mine; std::map<int, Picture> pics; bool live = false, asked = false, renamed = false, picked = false, seek = false, adopted = false; std::wstring doc, want; ULONGLONG wantAt = 0; bool chosen = false, exact = false; int base = 0; } D;      // doc: a file that is written for page by page, without PowerPoint. want: the deck that was chosen and is not in front yet. chosen: it came from the file window or a list. exact: the number of pages is known; otherwise base is where it started and pages can be added
static bool isSlides() { return D.doc.empty() || isDeck(D.doc); }
static const wchar_t* unit() { return isSlides() ? L"slide" : L"page"; } static const wchar_t* units() { return isSlides() ? L"slides" : L"pages"; } static std::wstring unitNo(int i) { return (isSlides() ? L"Slide " : L"Page ") + std::to_wstring(i); }
// seek: no points were found yet, and the names of the slides may help. adopted: they were found under another file name. picked: PowerPoint was chosen, and the first answer is still to come
static std::wstring tidy(std::wstring t) { for (auto& c : t) if (c == L'\r' || c == L'\v') c = L'\n'; size_t a = 0; while (a < t.size() && t[a] == L'\n') a++; size_t e = t.find_last_not_of(L" \n\t"); return e == std::wstring::npos || e < a ? L"" : t.substr(a, e + 1 - a); }
static const std::wstring& pointsOf(const Card& c) { auto m = D.mine.find(c.id); return m == D.mine.end() ? c.notes : m->second; }
static const std::wstring& nameOf(const Card& c) { return c.title.empty() ? c.first : c.title; }
static std::vector<int> onScript;      // for each section of the script, its slide or page. In a document the pages without points are left out: nothing turns them for the reader
static std::wstring deckScript() {
    std::wstring t; onScript.clear(); const bool any = std::any_of(D.cards.begin(), D.cards.end(), [](const Card& c) { return !tidy(pointsOf(c)).empty(); });
    for (int i = 1; i <= (int)D.cards.size(); i++) { auto& c = D.cards[i - 1]; if (!D.doc.empty() && (any ? tidy(pointsOf(c)).empty() : i > 1)) continue; std::wstring s = asScript(i, nameOf(c), pointsOf(c)); if (!D.doc.empty()) s = L"# " + unitNo(i) + s.substr(s.find(L'\n')); t += s; onScript.push_back(i); } return t;
}
static int slideOf(int id) { for (size_t i = 0; i < D.cards.size(); i++) if (D.cards[i].id == id) return (int)i + 1; return 0; }
static int readySlides() { int n = 0; for (auto& c : D.cards) n += !tidy(pointsOf(c)).empty(); return n; }
static bool onDisk(const std::wstring& name) { return name.find_first_of(L"\\/") != std::wstring::npos; }      // a deck that was never saved is only called Presentation1, and so is the next one
static std::wstring leaf(const std::wstring& p) { return p.substr(p.find_last_of(L"\\/") + 1); }
static std::wstring deckFile(std::wstring name) { std::wstring d = dataDir() + L"\\decks"; CreateDirectoryW(d.c_str(), nullptr); UINT64 k = 14695981039346656037ull; for (auto c : name) { k ^= towlower(c); k *= 1099511628211ull; } wchar_t b[32]; swprintf(b, 32, L"\\%08x%08x.txt", (UINT)(k >> 32), (UINT)k); return d + b; }
static void saveMine() {
    if (!onDisk(D.name)) return; std::wstring f = deckFile(D.name), t = D.name + L"\n"; if (D.mine.empty()) { decksWritten(); MoveFileExW(f.c_str(), (f + L".old").c_str(), MOVEFILE_REPLACE_EXISTING); return; }
    for (auto& m : D.mine) { int i = slideOf(m.first); t += L"@@ " + std::to_wstring(m.first) + (i && !nameOf(D.cards[i - 1]).empty() ? L" " + nameOf(D.cards[i - 1]) : L"") + L"\n"; size_t a = 0; while (a <= m.second.size()) { size_t e = std::min(m.second.find(L'\n', a), m.second.size()); if (!m.second.compare(a, 2, L"@@")) t += L' '; t += m.second.substr(a, e - a) + L"\n"; a = e + 1; } }
    writeFile(f, t);
}
static bool sameDeck(const std::wstring& t, const std::vector<Card>& cards) {      // t: the points of a deck with the same file name in another folder. It was moved or copied, or it is a different deck: new decks give their slides the same numbers
    int same = 0, other = 0, lost = 0, all = 0; size_t a = 0; while ((a = t.find(L"\n@@ ", a)) != std::wstring::npos) { a += 4; std::wstring l = t.substr(a, t.find(L'\n', a) - a); int id = _wtoi(l.c_str()); size_t k = l.find(L' '); auto c = std::find_if(cards.begin(), cards.end(), [&](const Card& q) { return q.id == id; }); all++; if (c == cards.end()) { lost++; continue; } if (k == std::wstring::npos) continue; if (nameOf(*c).empty()) return false; (l.substr(k + 1) == nameOf(*c) ? same : other)++; }      // no name yet: onLook asks again when the words on the slides have been read
    if (same || other) return same > other; std::wstring was = t.substr(0, t.find(L'\n')); return lost * 2 <= all && was.size() > 2 && was[1] == L':' && GetDriveTypeW(was.substr(0, 3).c_str()) == DRIVE_FIXED && GetFileAttributesW(was.c_str()) == INVALID_FILE_ATTRIBUTES;      // slides without titles: only when the first file is gone
}
static std::map<std::wstring, std::pair<DWORD, std::map<int, std::wstring>>> unsavedDecks;      // the points of decks that have no file yet, while another deck is open
static bool justSaved(const std::wstring& p, bool known) {      // and not another deck that looks the same. A deck in the cloud has no file here to look at
    WIN32_FILE_ATTRIBUTE_DATA a; if (p.size() < 3 || p[1] != L':' || !GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return known; FILETIME n; GetSystemTimeAsFileTime(&n); auto t = [](FILETIME f) { return (ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime; }; return t(n) < t(a.ftLastWriteTime) + 2 * 60 * 10000000ull;
}
static bool sameTitles(const std::wstring& t, const std::vector<Card>& cards) {      // a deck that was given another name: its old file is gone, and every slide with points is here with its title
    int same = 0; size_t a = 0; while ((a = t.find(L"\n@@ ", a)) != std::wstring::npos) { a += 4; std::wstring l = t.substr(a, t.find(L'\n', a) - a); int id = _wtoi(l.c_str()); size_t k = l.find(L' '); auto c = std::find_if(cards.begin(), cards.end(), [&](const Card& q) { return q.id == id; }); if (c == cards.end() || k == std::wstring::npos || l.substr(k + 1) != nameOf(*c)) return false; same++; }
    std::wstring was = t.substr(0, t.find(L'\n')); return same > (was.substr(0, was.find_last_of(L"\\/")) == D.name.substr(0, D.name.find_last_of(L"\\/")) ? 0 : 1) && was.size() > 2 && was[1] == L':' && GetDriveTypeW(was.substr(0, 3).c_str()) == DRIVE_FIXED && GetFileAttributesW(was.c_str()) == INVALID_FILE_ATTRIBUTES;
}
static bool lostFile(const std::wstring& t) { std::wstring was = t.substr(0, t.find(L'\n')); return was.size() > 2 && was[1] == L':' && GetDriveTypeW(was.substr(0, 3).c_str()) == DRIVE_FIXED && GetFileAttributesW(was.c_str()) == INVALID_FILE_ATTRIBUTES; }      // a document that was moved: its pages have no names to tell it by
static void loadMine(const std::vector<Card>& cards) {
    D.mine.clear(); if (!onDisk(D.name)) return; decksWritten(); std::wstring t; auto named = [&](const std::wstring& f) { return readFile(f, t, nullptr) && !_wcsicmp(leaf(t.substr(0, t.find(L'\n'))).c_str(), leaf(D.name).c_str()); };
    if (!named(deckFile(D.name))) {      // the deck was moved or copied to another folder: use the points of the deck with the same file name
        std::wstring dir = dataDir() + L"\\decks\\"; bool got = false; WIN32_FIND_DATAW w; HANDLE h = FindFirstFileW((dir + L"*.txt").c_str(), &w); if (h != INVALID_HANDLE_VALUE) { do got = named(dir + w.cFileName) ? (D.doc.empty() ? sameDeck(t, cards) : lostFile(t)) : D.doc.empty() && sameTitles(t, cards); while (!got && FindNextFileW(h, &w)); FindClose(h); } if (!got) return; D.adopted = true;
    }
    size_t a = t.find(L'\n'); std::wstring* to = nullptr; while (a != std::wstring::npos && ++a < t.size()) { size_t e = t.find(L'\n', a); std::wstring l = t.substr(a, e == std::wstring::npos ? e : e - a); if (!l.compare(0, 3, L"@@ ")) to = &D.mine[_wtoi(l.c_str() + 3)]; else if (to) *to += l + L"\n"; a = e; }
    for (auto& m : D.mine) m.second = tidy(m.second);
    if (D.doc.empty()) for (auto m = D.mine.begin(); m != D.mine.end() && m->first < 256;) {      // written without PowerPoint, where a slide has only its place. PowerPoint's own numbers start at 256
        if (m->first < 1 || m->first > (int)cards.size()) { ++m; continue; } auto& to = D.mine[cards[m->first - 1].id]; if (to.empty()) to = m->second; else if (to != m->second) to += L"\n\n" + m->second; m = D.mine.erase(m); D.adopted = true;
    }
}
static void seedDeck(int slide); static void beginWrite(int slide = 0); static bool slideWasReloaded(); static bool E_unsaved(); static void undoOf(const std::wstring& name, const std::wstring& now);
static std::atomic<int> deckRun{0}, goSlide{0}, nearSlide{0}; static std::atomic<bool> wantPics{false}; static std::atomic<int> picMid{1}, picSpan{12}; static std::mutex dropLock; static std::vector<int> dropped;      // picMid, picSpan: only the slides around the ones in view have a picture, each takes a megabyte. dropped: slides whose picture was let go. goSlide: show this slide in PowerPoint. nearSlide: the one being written for, to be looked at first
static void readShape(IDispatch* s, std::vector<split::Words>& out, int& left, int deep = 0) {
    if (--left < 0) return; const int type = number(s, L"Type"); if (type == 6 && deep < 3) { auto g = node(s, L"GroupItems"); int n = number(g.Get(), L"Count"); for (int i = 1; i <= n && left > 0; i++) readShape(node(g.Get(), L"Item", i).Get(), out, left, deep + 1); return; }      // 6 is a group
    if (type == 14) { int k = number(node(s, L"PlaceholderFormat").Get(), L"Type"); if (k >= 13 && k <= 16) return; }      // slide number, header, footer and date
    if (!number(s, L"HasTextFrame")) return; auto f = node(s, L"TextFrame"); if (!number(f.Get(), L"HasText")) return; auto r = node(f.Get(), L"TextRange"); std::wstring t = words(r.Get(), L"Text"); if (split::blank(t)) return;
    out.push_back({t, (float)number(node(r.Get(), L"Font").Get(), L"Size"), (float)number(s, L"Top"), (float)number(s, L"Left")});
}
static bool readPicture(const std::wstring& file, Look& l) {      // a PNG on disk as pixels
    static const GUID factory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}}, premultiplied = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10}};
    ComPtr<IWICImagingFactory> f; ComPtr<IWICBitmapDecoder> d; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICFormatConverter> c;
    if (FAILED(CoCreateInstance(factory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) || FAILED(f->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &d)) || FAILED(d->GetFrame(0, &frame)) || FAILED(f->CreateFormatConverter(&c))
        || FAILED(c->Initialize(frame.Get(), premultiplied, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(c->GetSize(&l.w, &l.h)) || !l.w || !l.h || l.w > 2000 || l.h > 2000) return false;
    l.px.resize((size_t)l.w * l.h * 4); return SUCCEEDED(c->CopyPixels(nullptr, l.w * 4, (UINT)l.px.size(), l.px.data()));
}
static bool exportSlide(IDispatch* slide, const std::wstring& file, int w, int h) {      // PowerPoint draws the slide into a small file of ours. The deck is not changed
    LPOLESTR n = const_cast<LPOLESTR>(L"Export"); DISPID id; if (!slide || FAILED(slide->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, &id))) return false; VARIANT a[4]; for (auto& v : a) VariantInit(&v);
    a[3].vt = a[2].vt = VT_BSTR; a[3].bstrVal = SysAllocString(file.c_str()); a[2].bstrVal = SysAllocString(L"PNG"); a[1].vt = a[0].vt = VT_I4; a[1].lVal = w; a[0].lVal = h; DISPPARAMS p{a, nullptr, 4, 0}; Var out; HRESULT hr = E_FAIL; for (int i = 0; i < 10; i++) { hr = slide->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD, &p, &out, nullptr, nullptr); if (hr != RPC_E_CALL_REJECTED && hr != RPC_E_SERVERCALL_RETRYLATER) break; Sleep(50); }
    SysFreeString(a[3].bstrVal); SysFreeString(a[2].bstrVal); return SUCCEEDED(hr);
}
static std::atomic<int> deckThreads{0};
static std::wstring picFile(int run) { wchar_t temp[MAX_PATH] = L""; GetTempPathW(MAX_PATH, temp); return temp + (L"teleprompter-slide-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(run) + L".png"); }
static void deckThread(int run, HWND h) {
    struct Count { Count() { deckThreads++; } ~Count() { deckThreads--; } } count;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); { std::wstring key, before; int last = -1, round = 0; std::vector<int> order; std::vector<std::wstring> titles, noted; std::set<int> read, drawn; std::map<int, int> failed; bool told = false;
    auto send = [&](Look* l) { l->run = run; if (deckRun != run || !PostMessageW(h, WM_APP + 22, 0, (LPARAM)l)) delete l; };
    while (deckRun == run) {
        noAnswer = false; auto d = new Deck; d->run = run; ComPtr<IDispatch> view, pres, all; int n = 0; if (auto app = powerPoint()) {
            auto shows = node(app.Get(), L"SlideShowWindows"); if (number(shows.Get(), L"Count")) { auto win = node(shows.Get(), L"Item", 1); view = node(win.Get(), L"View"); pres = node(win.Get(), L"Presentation"); d->live = true; } else { view = node(node(app.Get(), L"ActiveWindow").Get(), L"View"); pres = node(app.Get(), L"ActivePresentation"); }
            if (int go = goSlide.exchange(0); go && !d->live) { Var v; ask(view.Get(), L"GotoSlide", &v, go); }      // never in a running show
            auto slide = node(view.Get(), L"Slide"); d->slide = number(slide.Get(), L"SlideIndex"); all = node(pres.Get(), L"Slides"); n = number(all.Get(), L"Count"); d->found = n > 0;
            if (n && d->slide) {
                if (HWND w = (HWND)(INT_PTR)number(app.Get(), L"HWND")) GetWindowThreadProcessId(w, &d->from); d->name = words(pres.Get(), L"FullName"); std::wstring k = d->name + L"|" + std::to_wstring(n) + L"|" + std::to_wstring(d->from), now = slideNotes(slide.Get()); if (k != key) { read.clear(); drawn.clear(); failed.clear(); told = false; }
                bool moved = d->slide > (int)order.size() || number(slide.Get(), L"SlideID") != order[d->slide - 1]; if (d->slide != last && last > 0 && last <= (int)order.size()) { read.erase(order[last - 1]); drawn.erase(order[last - 1]); told = false; }      // what was left may have been changed
                if (!moved && k == key && ++round % 12 == 0) for (int i = 1; i <= n && !moved && deckRun == run; i++) { auto s = node(all.Get(), L"Item", i); moved = number(s.Get(), L"SlideID") != order[i - 1] || slideTitle(s.Get()) != titles[i - 1]; }      // slides that were moved or renamed keep the count
                bool edited = !moved && k == key && now != noted[d->slide - 1]; if (!moved && !edited && k == key && last > 0 && d->slide != last && last <= n) edited = slideNotes(node(all.Get(), L"Item", last).Get()) != noted[last - 1];      // typed in PowerPoint just before the next slide was chosen
                if (k != key || moved || edited) { order.clear(); titles.clear(); noted.clear(); for (int i = 1; i <= n && deckRun == run; i++) { auto s = node(all.Get(), L"Item", i); order.push_back(number(s.Get(), L"SlideID")); titles.push_back(slideTitle(s.Get())); noted.push_back(slideNotes(s.Get())); d->cards.push_back({order.back(), titles.back(), tidy(noted.back()), L"", L""}); } d->fresh = true; key = k;
                    if (!before.empty() && before != d->name) { auto decks = node(app.Get(), L"Presentations"); for (int i = 1, all_ = number(decks.Get(), L"Count"); i <= all_ && !d->open; i++) d->open = words(node(decks.Get(), L"Item", i).Get(), L"FullName") == before; } if (!noAnswer) before = d->name; }
                if (noAnswer || d->name.empty()) { key.clear(); d->fresh = false; d->found = false; }      // half an answer would look like slides without notes: ask again
                last = d->slide; }
        }
        if (noAnswer) { delete d; for (int i = 0; i < 10 && deckRun == run; i++) Sleep(50); continue; }
        const bool live = d->live, found = d->found && d->slide; if (deckRun != run || !PostMessageW(h, WM_APP + 10, 0, (LPARAM)d)) delete d;
        // Then, a little at a time, what is on the slides: the words, and pictures while somebody writes. The slide that is open comes first.
        const ULONGLONG until = GetTickCount64() + 150; { std::lock_guard<std::mutex> l(dropLock); for (int id : dropped) { drawn.erase(id); failed.erase(id); } dropped.clear(); } auto next = [&](const std::set<int>& done) { int here = nearSlide, best = -1; for (int i = 0; i < (int)order.size(); i++) if (!done.count(order[i]) && (&done != &drawn || i + 1 == here || std::abs(i + 1 - picMid) <= picSpan) && (best < 0 || std::abs(i + 1 - here) < std::abs(best + 1 - here))) best = i; return best; };
        while (found && deckRun == run && GetTickCount64() < until) {
            int i = next(read); if (i < 0) { if (!told) { told = true; send(new Look); } break; } auto shapes = node(node(all.Get(), L"Item", i + 1).Get(), L"Shapes"); std::vector<split::Words> w; int many = number(shapes.Get(), L"Count"), left = 160; for (int k = 1; k <= many && left > 0 && deckRun == run; k++) readShape(node(shapes.Get(), L"Item", k).Get(), w, left); if (noAnswer) break;
            auto l = new Look; l->id = order[i]; l->words = true; l->first = titles[i].empty() ? split::nameOf(w) : L""; l->body = split::draft(w, titles[i].empty() ? l->first : titles[i]); read.insert(order[i]); send(l);
        }
        if (found && wantPics && !live && deckRun == run) if (int i = next(drawn); i >= 0) {
            auto size = node(pres.Get(), L"PageSetup"); int sw = std::max(1, number(size.Get(), L"SlideWidth")), sh = number(size.Get(), L"SlideHeight"); auto l = new Look; l->id = order[i]; std::wstring file = picFile(run); bool ok = exportSlide(node(all.Get(), L"Item", i + 1).Get(), file, 480, std::clamp(480 * sh / sw, 60, 900)) && readPicture(file, *l); DeleteFileW(file.c_str());
            if (ok || ++failed[order[i]] > 2) drawn.insert(order[i]); if (ok) send(l); else delete l;
        }
        for (int i = 0; i < (wantPics && !live && found && next(drawn) >= 0 ? 1 : 5) && deckRun == run && !goSlide; i++) Sleep(50);
    } }
    CoUninitialize();
}
static void refreshDeck() { D.renamed = false; bool was = A.playing; float keep = A.scroll; setScript(deckScript()); A.playing = was; A.scroll = A.target = std::min(keep, A.layoutH); }
static void onLook(Look* l) {
    if (l->run == deckRun && A.slides) {
        if (!l->id) {
            if (D.seek && D.mine.empty() && !D.cards.empty() && !(A.writing && E_unsaved())) { loadMine(D.cards); if (D.adopted) { D.adopted = false; saveMine(); } if (!D.mine.empty()) { if (A.playing) D.renamed = true; else { int at = A.slide; refreshDeck(); if (at && at <= (int)A.sections.size()) A.scroll = A.target = posY(A.sections[at - 1].pos); if (A.writing) slideWasReloaded(); } } }      // a deck under a new name is known by the names of its slides, and they are here now
            D.seek = false; if (D.renamed && !D.mine.empty()) saveMine();      // with the names that the slides have now
            if (D.renamed && !A.playing && !A.writing) { int at = A.slide; refreshDeck(); if (at && at <= (int)A.sections.size()) A.scroll = A.target = posY(A.sections[at - 1].pos); } }      // now the slides without a title have a name
        else if (int i = slideOf(l->id)) { auto& c = D.cards[i - 1]; if (l->words) { if (c.title.empty() && c.first != l->first) D.renamed = true; c.first = l->first; c.body = l->body; } else { auto& p = D.pics[l->id]; p.px = std::move(l->px); p.w = l->w; p.h = l->h; p.b.Reset();
            std::lock_guard<std::mutex> g(dropLock); for (auto q = D.pics.begin(); q != D.pics.end();) { const int at = slideOf(q->first); if (at && (at == nearSlide || std::abs(at - picMid) <= picSpan + 6)) ++q; else { dropped.push_back(q->first); q = D.pics.erase(q); } } } A.dirty = true; }
    } delete l;
}
static void addPages(int n) { n = std::min(n, 250); while ((int)D.cards.size() < n) D.cards.push_back({(int)D.cards.size() + 1, L"", L"", L"", L""}); }
static bool isWanted(const std::wstring& name) {      // a deck in the cloud has an address, where a space is %20. On this PC the folder counts too: two decks can have the same name
    if (name.size() > 2 && D.want.size() > 2 && name[1] == L':' && D.want[1] == L':') { auto whole = [](const std::wstring& p) { wchar_t b[2048]; DWORD n = GetLongPathNameW(p.c_str(), b, 2048); return n && n < 2048 ? std::wstring(b, n) : p; }; return !_wcsicmp(whole(name).c_str(), whole(D.want).c_str()); }
    std::wstring a = leaf(name), t; for (size_t i = 0; i < a.size(); i++) if (a[i] == L'%' && i + 2 < a.size() && iswxdigit(a[i + 1]) && iswxdigit(a[i + 2])) { t += (wchar_t)wcstol(a.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; } else t += a[i]; const std::wstring w = leaf(D.want); return !_wcsicmp(a.c_str(), w.c_str()) || !_wcsicmp(t.c_str(), w.c_str());
}
static void onDeck(Deck* d) {
    if (d->run != deckRun || !A.slides) { delete d; return; }
    if (!D.want.empty()) { if (!d->found || !isWanted(d->name)) { delete d; return; } D.want.clear(); if (A.panel == WAITING) A.panel = NONE; A.toastEnd = 0; }      // another deck may be in front until PowerPoint has opened the chosen one
    D.live = d->live; bool start = false; if (d->found) D.asked = true;
    if (d->fresh) {
        if (A.writing) commit();      // against the slides it was written for
        bool same = d->name == D.name; if (!same) {      // a new deck that has just been saved keeps its points. Another deck can look the same, since all new decks number their slides alike, so what is kept for a deck is never written over
            bool alike = D.from == d->from && !d->open && d->cards.size() == D.cards.size(); for (size_t i = 0; alike && i < d->cards.size(); i++) alike = d->cards[i].id == D.cards[i].id && d->cards[i].title == D.cards[i].title;
            const bool titled = std::count_if(d->cards.begin(), d->cards.end(), [](const Card& c) { return !c.title.empty(); }) > 1, saved = alike && onDisk(d->name) && justSaved(d->name, titled || !onDisk(D.name) || leaf(d->name) == leaf(D.name)) && GetFileAttributesW(deckFile(d->name).c_str()) == INVALID_FILE_ATTRIBUTES;      // also with Save As
            if (!onDisk(D.name)) { if (d->open && !D.mine.empty()) unsavedDecks[D.name] = {D.from, D.mine}; else unsavedDecks.erase(D.name); } same = saved; undoOf(D.name, saved ? d->name : L""); D.name = d->name;
            if (saved) saveMine(); else { loadMine(d->cards); D.pics.clear(); if (auto u = unsavedDecks.find(D.name); u != unsavedDecks.end() && u->second.first == d->from) D.mine = u->second.second; D.seek = D.mine.empty() && D.doc.empty(); } }
        else if (!onDisk(D.name) && D.from && d->from && D.from != d->from) { undoOf(D.name, L""); D.mine.clear(); D.pics.clear(); }      // PowerPoint was started again and calls another new deck Presentation1
        D.from = d->from;      // a new deck that has just been saved keeps its points
        if (same) for (auto& c : d->cards) if (int i = slideOf(c.id)) { c.first = D.cards[i - 1].first; c.body = D.cards[i - 1].body; } const int open = A.slide && A.slide <= (int)D.cards.size() ? D.cards[A.slide - 1].id : 0; D.cards = std::move(d->cards); if (!D.doc.empty()) { D.base = (int)D.cards.size(); D.exact = d->exact; int most = 0; for (auto& m : D.mine) if (!tidy(m.second).empty() && (!isSlides() || m.first < 256)) most = std::max(most, m.first); addPages(most); } const bool older = D.adopted; if (D.adopted || (same && !D.mine.empty())) { D.adopted = false; saveMine(); } refreshDeck(); A.slide = 0;
        if (D.picked) {
            D.picked = false; if (A.panel == SCRIPT || (A.panel == OPENFILE && A.decks)) A.panel = NONE; int k = readySlides(), n = (int)D.cards.size(); start = !D.live && !A.writing && (D.chosen ? D.mine.empty() && k < n : !k); if (!start) toast(!D.doc.empty() && older ? std::wstring(L"These points are from an earlier file with this name. Press Write to change them") : !D.doc.empty() ? L"Your points for " + leaf(D.name) + L" are back. Press play when you are ready" : k == n ? L"Reading the notes of " + leaf(D.name) + L". They follow your slides" : std::to_wstring(k) + L" of " + std::to_wstring(n) + L" slides have notes. Press Write to add the others"); }
        if (A.writing) { if (!slideWasReloaded()) { seedDeck(d->slide); A.slide = d->slide; } else if (d->slide && open && slideOf(open) == d->slide) A.slide = d->slide; }      // the same slide is open there: the caret stays where it is
    }
    if (A.writing && d->slide && d->slide != A.slide && d->slide <= (int)D.cards.size() && !A.focus) { commit(); seedDeck(d->slide); }      // choosing a slide in PowerPoint moves the editor to it
    if (d->slide && d->slide <= (int)A.sections.size() && d->slide != A.slide) { A.slide = d->slide; A.target = posY(A.sections[d->slide - 1].pos); }
    if (start) { const int k = readySlides(); beginWrite(); if (D.doc.empty()) toast(k ? std::to_wstring(k) + L" of " + std::to_wstring(D.cards.size()) + L" slides have PowerPoint notes. Add the others here" : L"No notes in this deck yet. Start with this slide"); }      // nothing to read, so the next thing is to write
    if (!d->found && !D.asked && A.panel == SCRIPT) { D.asked = true; A.panel = OPENFILE; findDocs(true); A.toastEnd = 0; }      // no deck is open: offer the newest ones
    A.dirty = true; delete d;
}
static void openInApp(const std::wstring& p) { std::thread([](std::wstring p, HWND h, int run) { bool ok = false; if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) { ok = files::open(p); CoUninitialize(); } if (!ok) PostMessageW(h, WM_APP + 26, run, 0); }, p, A.h, deckRun.load()).detach(); }
static void beginFile(const std::wstring& p) {      // the slides or pages of this file come next. The script of this app is kept aside
    ++docRun; ++deckRun; if (!A.slides) { A.ownRaw = A.raw; A.ownPath = A.path; A.path.clear(); } A.slides = true; A.slide = 0; if (!D.name.empty() && !onDisk(D.name) && !D.mine.empty()) unsavedDecks[D.name] = {D.from, D.mine};
    D = {}; D.asked = D.picked = D.chosen = true; D.name.clear(); goSlide = 0; nearSlide = 1; (void)p;
}
static void openDeck(const std::wstring& p) {
    beginFile(p); D.want = p; D.wantAt = GetTickCount64(); A.panel = WAITING; std::thread(deckThread, deckRun.load(), A.h).detach(); openInApp(p);
}
static void pageThread(int run, HWND h, std::wstring p) {      // how many pages the file has, and for a PDF what is on them. The file is only read
    struct Count { Count() { deckThreads++; } ~Count() { deckThreads--; } } count; CoInitializeEx(nullptr, COINIT_MULTITHREADED); {
        const bool deck = isDeck(p); files::Pdf pdf; bool drawn_ = false; int n = 0; if (endsIn(p, {L".pdf"}) && pdf.open(p)) { drawn_ = true; n = pdf.pages(); } else n = files::count(p, deck);
        auto d = new Deck; d->run = run; d->found = d->fresh = true; d->name = p; d->exact = n > 0 && (drawn_ || deck); n = std::clamp(n, 1, deck ? 250 : drawn_ ? 2000 : 250); for (int i = 1; i <= n; i++) d->cards.push_back({i, L"", L"", L"", L""}); if (deckRun != run || !PostMessageW(h, WM_APP + 10, 0, (LPARAM)d)) delete d;
        std::set<int> drawn, failed; while (drawn_ && deckRun == run) {
            { std::lock_guard<std::mutex> l(dropLock); for (int id : dropped) drawn.erase(id); dropped.clear(); } int best = 0; const int here = nearSlide; if (wantPics) for (int i = 1; i <= n; i++) if (!drawn.count(i) && !failed.count(i) && (i == here || std::abs(i - picMid) <= picSpan) && (!best || std::abs(i - here) < std::abs(best - here))) best = i;
            if (!best) { for (int i = 0; i < 4 && deckRun == run; i++) Sleep(50); continue; } auto l = new Look; l->run = run; l->id = best; const bool ok = pdf.picture(best, 480, l->px, l->w, l->h) && l->w && l->h && l->px.size() == (size_t)l->w * l->h * 4; (ok ? drawn : failed).insert(best); if (!ok || deckRun != run || !PostMessageW(h, WM_APP + 22, 0, (LPARAM)l)) delete l;
        }
    } CoUninitialize();
}
static void showPages(const std::wstring& p, bool open) {      // any file that PowerPoint does not open: a place to write for each page
    beginFile(p); D.doc = p; if (A.panel) A.panel = NONE; std::thread(pageThread, deckRun.load(), A.h, p).detach(); if (open) openInApp(p);
}
static void leaveSlides(bool restore) { if (!A.slides) return; ++deckRun; onScript.clear(); A.slides = false; A.slide = 0; D.pics.clear(); D.doc.clear(); D.want.clear(); if (A.panel == WAITING) A.panel = NONE; if (restore) { A.path = A.ownPath; setScript(A.ownRaw); } }
static void setSlides(bool on) { ++docRun; rehearsal::forget(); D.asked = false; D.picked = on; if (!on) { leaveSlides(true); toast(L"Back to your own script"); return; } A.ownRaw = A.raw; A.ownPath = A.path; A.path.clear(); A.slides = true; A.slide = 0; D.cards.clear(); D.pics.clear(); D.doc.clear(); D.want.clear(); D.renamed = D.chosen = false; goSlide = 0; std::thread(deckThread, ++deckRun, A.h).detach(); toast(L"Looking for PowerPoint"); }
static float slideEnd() { return A.slides && A.slide && A.slide < (int)A.sections.size() ? std::max(posY(A.sections[A.slide - 1].pos), posY(A.sections[A.slide].pos) - A.size * 2.2f) : A.layoutH; }

// ---------- modes ----------
static void registerKeys(bool typing = false, int also = 0);
static void applyModeStyles() {
    DWORD err = 0;
    bool fallback = false;
    compat::applyWindowStyles(A.h, A.mode, A.writing, A.alwaysOnTop, A.locked || A.hidden, fallback, err);
    if (fallback && !A.layeredFallback) {
        A.log.record("recovery", "window_style", "WS_EX_LAYERED+WS_EX_TRANSPARENT rejected by OS/DComp; fell back to WM_NCHITTEST HTTRANSPARENT", err);
    }
    A.layeredFallback = fallback;
    if (!shown()) protect();
}
static void clickThrough(bool on) {
    DWORD err = 0;
    bool fallback = false;
    compat::applyWindowStyles(A.h, A.mode, A.writing, A.alwaysOnTop, on, fallback, err);
    if (fallback && !A.layeredFallback) {
        A.log.record("recovery", "click_through", "SetLayeredWindowAttributes failed; using HTTRANSPARENT fallback", err);
    }
    A.layeredFallback = fallback;
    DWORD a = 0;
    if (!shown() && (!GetWindowDisplayAffinity(A.h, &a) || a != WDA_EXCLUDEFROMCAPTURE)) protect();
}
// A locked or hidden window takes no clicks, so its shortcut is the way back. It works then even if shortcuts are switched off, and without it there is no locking or hiding.
static bool have[16];      // which shortcuts Windows gave to this app
static bool wayBack(int id, const wchar_t* key) {
    registerKeys(false, id); if (have[id]) return true; registerKeys(); toast(std::wstring(L"Another app uses Ctrl+Alt+") + key + L", so there would be no way back"); return false;
}
static void setLock(bool on) { finishWrite(); if (on && !wayBack(4, L"L")) return; if (on && A.open) setOpen(false);      // a locked window takes no clicks, so the button could not hide it
    A.locked = on; A.panel = A.hover = A.press = NONE; clickThrough(on || A.hidden); registerKeys(); if (!on) toast(L"Unlocked"); A.dirty = true; }
static void setHidden(bool on) { A.gone = false; finishWrite(); if (on && !wayBack(5, L"H")) return; if (on && A.open) setOpen(false); A.hidden = on; A.panel = A.hover = A.press = NONE; clickThrough(on || A.locked); registerKeys(); A.seen = A.unseen = 0; A.dirty = true; }
static void newRun() { A.elapsed = A.count = 0; A.started = false; rehearsal::begin(); }
static void toStart() { A.scroll = A.target = 0; std::fill(V.said_.begin(), V.said_.end(), 0); V.fresh0 = V.fresh1 = 0; V.f.moveTo(0); gradScriptDirty = true; A.playing = false; newRun(); }
static void endRun(bool sure); static int pointNow();
static void reset() { toStart(); toast(L"Back to the start, timer cleared"); }
static void play() { if (concealed()) return; if (!A.playing && A.byPoint && A.length < 1) toast(A.globalHotkeys ? L"Timer on. Ctrl+Alt+Down goes to the next point" : L"Timer on. Click a point to go to it"); if (!A.playing && A.target >= A.layoutH - 1) toStart(); A.playing = !A.playing;      // after the end it starts anew, with the clock at zero
    if (!A.playing && A.count <= 0) endRun(false);
    A.count = A.playing && A.countdown && A.elapsed == 0 ? 3.f : 0; A.pace = A.voice && !speaking ? 0.f : 1.f; A.started = true; if (A.playing) scriptChosen(); A.dirty = true; }
static void scrollBy(float d) { A.target = std::clamp(A.target + d, 0.f, A.layoutH); A.dirty = true; }
static float posY(UINT32 pos) { if (!script) return 0; FLOAT x, y; DWRITE_HIT_TEST_METRICS m; script->HitTestTextPosition(pos, FALSE, &x, &y, &m); return y; }
static void jump(int dir) {
    if (A.sections.empty()) return; float best = dir > 0 ? A.layoutH : 0; 
    for (auto& s : A.sections) { float y = posY(s.pos); if (dir > 0 && y > A.target + A.size * .6f) { best = y; break; } if (dir < 0 && y < A.target - 2) best = y; } A.target = best; A.dirty = true;
}
static void step(int dir) {      // to the next or previous point or heading
    float best = dir > 0 ? A.layoutH : 0; for (auto p : A.stops) { float y = posY(p); if (dir > 0 && y > A.target + A.size * .6f) { best = y; break; } if (dir < 0 && y < A.target - 2) best = y; } A.target = best; A.dirty = true;      // a heading at the top lies a little lower than the start: a press that only went there would seem to do nothing
}
static void readChapters() { if (chaptersRead || !script) return; chaptersRead = true; chapters.clear(); for (size_t i = 0; i < A.sections.size(); i++) if (!i || A.sections[i].pos != A.sections[i - 1].pos) chapters.push_back({posY(A.sections[i].pos) / A.layoutH, (int)i}); }
static std::wstring chapterAt(float f) { readChapters(); std::wstring n; for (auto& c : chapters) if (c.first <= f + .001f && (size_t)c.second < A.sections.size()) n = A.sections[c.second].name; return n; }
static void seekTo(float x) { if (concealed()) return; A.target = std::clamp((x - SEEK_X) / (W() - 2 * SEEK_X), 0.f, 1.f) * A.layoutH; A.dirty = true; }
static int chapterNow() { readChapters(); int n = -1; for (size_t i = 0; i < chapters.size(); i++) if (chapters[i].first * A.layoutH <= A.target + 2) n = (int)i; return n; }      // -1: before the first
static void tickRun(double dt, float was) { const int at = chapterNow(); rehearsal::tick(dt, at, (int)chapters.size(), was / A.layoutH, A.target / A.layoutH, A.size * 1.42f * 4 / A.layoutH, scriptVersion); }
static void endRun(bool sure) {      // sure: the last line has gone by. Otherwise somebody pressed pause, and it counts only close to the end
    if (byWords() && std::count(V.said_.begin(), V.said_.end(), 0) * 5 > (long long)V.said_.size()) rehearsal::now.skipped = true;      // more than a fifth was not heard, so the words say nothing about the pace
    readChapters(); if (!sure && A.target < A.layoutH * .9f && !(A.byPoint && pointNow() >= A.points)) return; std::vector<std::wstring> names; for (auto& c : chapters) names.push_back(A.sections[c.second].name);
    if (!rehearsal::end(A.words, A.byPoint, std::move(names)) || A.panel || A.locked || A.hidden || A.writing || concealed() || (A.slides && D.live)) return; A.runTop = 0; A.panel = RUN; A.dirty = true;      // never over a slide show, and never when nobody asked and something else is open
}
static void skip(int dir) { if (A.byPoint) step(dir); else if (A.sections.size() > 1) jump(dir); else scrollBy(dir * A.size * 1.42f * 3); }      // the next point, or section, or a few lines
static int pointNow() { int n = 0; for (auto& r : A.ranges) if (r.kind == DOTS_ && posY(r.pos) <= A.target + 2) n++; return n; }
static void snap() {
    MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromWindow(A.h, MONITOR_DEFAULTTONEAREST), &mi);
    RECT r; GetWindowRect(A.h, &r); int w = r.right - r.left;
    int dpiNow = (int)GetDpiForWindow(A.h); if (dpiNow > 0) A.dpi = (UINT)dpiNow;
    HWND insertAfter = A.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
    int x = (mi.rcWork.left + mi.rcWork.right - w) / 2;
    int y = mi.rcWork.top + MulDiv(4, A.dpi, 96);
    SetWindowPos(A.h, insertAfter, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    toast(L"Parked under the camera");
}
static void rescue(); static HWND beforeMode = nullptr;      // who had the keyboard before Standard mode took it
static void setMode(compat::PresentationMode to) {
    if (to == A.mode) return;
    const bool wasStandard = A.mode == compat::MODE_STANDARD_WIN, wasSmall = A.mode == compat::MODE_COMPACT_BAR; if (!wasSmall) A.modeBefore = (int)A.mode; if (to == compat::MODE_COMPACT_BAR) A.tall = H();
    A.mode = to;
    if (A.mode == compat::MODE_STANDARD_WIN) {
        A.alwaysOnTop = false;
    } else if (A.mode == compat::MODE_COMPACT_BAR) {
        A.alwaysOnTop = true;
        RECT r; GetWindowRect(A.h, &r);
        int targetH = MulDiv((int)MIN_H, A.dpi, 96);
        SetWindowPos(A.h, HWND_TOPMOST, r.left, r.top, r.right - r.left, targetH, SWP_NOACTIVATE);
    } else {
        A.alwaysOnTop = true;
    }
    if (wasSmall && A.tall > MIN_H + 1) { RECT r; GetWindowRect(A.h, &r); SetWindowPos(A.h, nullptr, 0, 0, r.right - r.left, MulDiv((int)A.tall, A.dpi, 96), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); rescue(); }      // as tall as it was before
    applyModeStyles();
    if (A.mode == compat::MODE_STANDARD_WIN) {
        HWND f = GetForegroundWindow(); beforeMode = f != A.h ? f : nullptr;
        SetForegroundWindow(A.h);
        SetFocus(A.h);
    } else if (wasStandard && !A.writing) {      // the other modes never keep the keyboard, or the slides would not react to keys
        if (GetForegroundWindow() == A.h && IsWindow(beforeMode) && IsWindowVisible(beforeMode) && !IsIconic(beforeMode)) { SetForegroundWindow(beforeMode); SetTimer(A.h, 3, 60, nullptr); }
        beforeMode = nullptr;
    }
    A.log.record("info", "presentation_mode", std::string("Switched mode to ") + diag::Logger::narrow(compat::modeName(A.mode)));
    syncDiagSnapshot();
    save();
    toast(A.mode == compat::MODE_COMPACT_BAR ? L"Small: a low strip over your slides" : L"Over your slides: it never takes the keyboard while you read");
}
// Hidden or normal. Hiding is always one press and happens at once. Opening asks for a second press when something says that others may be watching.
static std::atomic<int> watchRun{0};
static void watchThread(int run, HWND h) {      // looks twice a second, and at once when Windows notes that a microphone or camera went on or off
    HKEY rk = nullptr; HANDLE ev = nullptr; auto drop = [&] { if (rk) RegCloseKey(rk); if (ev) CloseHandle(ev); rk = nullptr; ev = nullptr; };
    if (!RegOpenKeyExW(HKEY_CURRENT_USER, watch::STORE, 0, KEY_NOTIFY, &rk) && !(ev = CreateEventW(nullptr, FALSE, FALSE, nullptr))) drop();
    bool armed = false; ULONGLONG last = 0;
    while (watchRun == run) {
        if (ev && !armed && !(armed = !RegNotifyChangeKeyValue(rk, TRUE, REG_NOTIFY_CHANGE_NAME | REG_NOTIFY_CHANGE_LAST_SET, ev, TRUE))) drop();      // before reading, or a change in between is lost
        auto s = new watch::Seen(watch::look()); if (!PostMessageW(h, WM_APP + 23, run, (LPARAM)s)) delete s;
        bool fired = false;
        for (int i = 0; i < 25 && !fired && watchRun == run; i++) {
            const DWORD w = armed ? WaitForSingleObject(ev, 20) : WAIT_TIMEOUT; if (!armed) Sleep(20);
            if (w == WAIT_OBJECT_0) { fired = true; armed = false; } else if (w == WAIT_FAILED) { drop(); armed = false; }
        }
        if (fired) { while (last && GetTickCount64() - last < 100 && watchRun == run) Sleep(20); last = GetTickCount64(); }      // at most ten looks a second
    }
    drop();
}
static void taskbar(bool on) {      // the shell does not always notice by itself that a window has become an ordinary one, or stopped being one
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); struct End { HRESULT hr; ~End() { if (SUCCEEDED(hr)) CoUninitialize(); } } end{com};
    ComPtr<ITaskbarList> t; if (FAILED(CoCreateInstance(__uuidof(TaskbarList), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&t))) || FAILED(t->HrInit())) return; if (on) t->AddTab(A.h); else t->DeleteTab(A.h);
}
static bool noSigns() { return A.test && GetEnvironmentVariableW(L"TELEPROMPTER_NOSIGNS", nullptr, 0); }      // the tests send their own
static watch::Seen signsNow() { auto s = noSigns() ? watch::Seen{} : watch::look(); if (A.mirrored || A.remote) s.add(watch::SCREEN, L""); if (A.slides && D.live) s.add(watch::SHOW, L""); return s; }
static void setOpen(bool on, unsigned why) {
    if (on == A.open) return; A.armed = 0; A.open = on;
    if (on) { A.openFrom = A.mode; A.openTop = A.alwaysOnTop; protect(); setMode(compat::MODE_STANDARD_WIN); taskbar(true); ++watchRun; if (!noSigns()) std::thread(watchThread, (int)watchRun, A.h).detach(); A.toastEnd = 0; A.whyEnd = GetTickCount64() + 8000; SetTimer(A.h, 6, 8050, nullptr); }
    else {
        ++watchRun; protect();      // first of all, out of the picture
        if (WINDOWPLACEMENT p{sizeof p}; (IsIconic(A.h) || IsZoomed(A.h)) && GetWindowPlacement(A.h, &p)) { p.flags = 0; p.showCmd = SW_SHOWNOACTIVATE; SetWindowPlacement(A.h, &p); }      // a hidden window has no taskbar button to come back from. Without the flags it takes its usual size, also when it filled the screen before it was minimized
        if (IsIconic(A.h) || IsZoomed(A.h)) ShowWindow(A.h, SW_SHOWNOACTIVATE);
        taskbar(false); if (A.mode == compat::MODE_STANDARD_WIN) { setMode(A.openFrom); A.alwaysOnTop = A.openTop; applyModeStyles(); } save(); A.whyHid = watch::why(why); A.sign = why; A.whyEnd = why ? GetTickCount64() + 12000 : 0; if (why) SetTimer(A.h, 6, 12050, nullptr);
        A.toastEnd = 0;      // the button says it, and says why
    }
    A.log.record("info", "exposure", on ? "Opened as a normal window" : why ? "Hidden by itself" : "Hidden"); A.shield = UNKNOWN; A.seen = A.unseen = 0; A.dirty = true;
}
static void askOpen();
static void pickMode(int to) {      // from the settings: Normal is the same thing as the button at the top
    if (to == compat::MODE_STANDARD_WIN) { askOpen(); return; } if (A.open) { A.openFrom = (compat::PresentationMode)to; setOpen(false); } else setMode((compat::PresentationMode)to);
}
static void askOpen() {
    if (A.open) return; const ULONGLONG now = GetTickCount64(); const auto s = signsNow(); if (now < A.armed && now - A.armedAt < GetDoubleClickTime() + 200) return;      // a double click is not an answer
    const bool more = !std::includes(A.asked.who.begin(), A.asked.who.end(), s.who.begin(), s.who.end());      // since the question
    if ((s.signs || A.playing) && (now >= A.armed || more)) { A.asked = s; A.armedAt = now; A.armed = now + 5000; A.whyHid = s.signs ? watch::why(s.signs) : L"your script is running"; A.whyEnd = 0; SetTimer(A.h, 6, 5050, nullptr); A.dirty = true; return; }
    A.allowed.clear(); for (auto& w : s.who) A.allowed[w] = now; setOpen(true);
}
static void onSigns(watch::Seen s) {      // what was there when it was opened is fine until it has been over for half a minute
    if (!A.open) return; if (A.slides && D.live) s.add(watch::SHOW, L""); if (A.mirrored || A.remote) s.add(watch::SCREEN, L""); const ULONGLONG now = GetTickCount64();
    unsigned fresh = 0; for (auto& w : s.who) if (auto i = A.allowed.find(w); i != A.allowed.end()) i->second = now; else fresh |= watch::signOf(w);
    for (auto i = A.allowed.begin(); i != A.allowed.end();) if (now - i->second > 30000) i = A.allowed.erase(i); else ++i;
    if (fresh) setOpen(false, fresh);
}
struct Slide { const wchar_t* name; float* v; float lo, hi; };
static Slide sliderAt(int row) {      // each panel has one or two sliders, then rows of buttons
    if (A.panel == FONT && row < 2) return row ? Slide{L"Margins", &A.margin, 0, MARGIN_MAX} : Slide{L"Text size", &A.size, TEXT_MIN, TEXT_MAX};
    if (A.panel == OPACITY && !row) return {L"Background", &A.alpha, ALPHA_MIN, 1};
    if (A.panel == OPACITY && row == 1) return {L"While playing", &A.glass, GLASS_MIN, GLASS_MAX};
    if (A.panel == SPEED && row < 2) return row ? Slide{L"Talk length", &A.length, 0, LENGTH_MAX} : Slide{L"Speed", &A.wpm, WPM_MIN, WPM_MAX};
    return {nullptr, nullptr, 0, 1};
}
static const float CARD = 70;
static float footNow() { return A.locked || A.writing ? FOOT : A.stage ? DOCK_BIG : DOCK; }
static float rowY(int i) { return panelTop() + ROW * i + ROW / 2; }
static int panelRows() { return A.panel == FONT || A.panel == SPEED ? 3 : A.panel == OPACITY ? 3 : A.panel == SETTINGS ? 4 : 0; }
static int startRows() { return A.open || A.decks || !docsReady ? 0 : std::clamp((int)((H() - footNow() - panelTop() - CARD - 88) / 30), 0, std::min(3, (int)docs.size())); }      // the files to go on with, where there is room
static float panelEnd() { return A.panel == KEYS ? panelTop() + 34 + 4 * 27 + 10 : A.panel == WAITING ? panelTop() + 76 : A.panel == SCRIPT ? panelTop() + CARD + 46 + (startRows() ? 30.f * startRows() + 30 : 0) : panelTop() + 8 + ROW * panelRows(); }
static D2D1_RECT_F track(int row) { float cy = rowY(row); return D2D1::RectF(PAD + 108, cy - 2.5f, W() - PAD - 84, cy + 2.5f); }
static void fitLength() {
    if (A.length < 1 || !A.words) return; if (A.byPoint) { wchar_t b[64]; swprintf(b, 64, L"%d points spread over %d min", A.points, (int)A.length); return toast(b); } float need = A.words / A.length; A.wpm = std::clamp(std::round(need), WPM_MIN, WPM_MAX); wchar_t b[96];
    if (need > WPM_MAX) swprintf(b, 96, L"Too long: %d words need %d a minute", A.words, (int)need); else if (need < WPM_MIN) swprintf(b, 96, L"The script is short for %d minutes", (int)A.length); else swprintf(b, 96, L"Speed set to %d words a minute to fit %d min", (int)A.wpm, (int)A.length); toast(b);
}
static void slideTo(int row, float x) { Slide s = sliderAt(row); if (!s.v) return; auto t = track(row); float f = std::clamp((x - t.left) / (t.right - t.left), 0.f, 1.f); *s.v = s.lo + f * (s.hi - s.lo); if (s.v != &A.alpha && s.v != &A.glass) *s.v = std::round(*s.v); if (A.panel == FONT) buildLayout(); if (s.v == &A.length) fitLength(); A.dirty = true; }
static void nudgeSize(float d) { A.size = std::clamp(A.size + d, TEXT_MIN, TEXT_MAX); buildLayout(); wchar_t b[32]; swprintf(b, 32, L"Text size %d", (int)A.size); toast(b); }
static std::wstring keyNews;      // a shortcut that another app has. Said under Settings: whoever has just started the app has other things to read
static const int SPIN_KEY = 12;      // the turn of the restart arrow
static void writeAct(Id id);
static void act(Id id) {
    if (id == HUSH) { if (A.open) setOpen(false); else A.armed = 0; A.dirty = true; return; } if (id == OPENLY) return askOpen();
    if (id == MIC) { if (A.writing) setMeter(!A.meter); else { A.panel = A.panel == MIC && micOn() ? NONE : MIC; setMeter(true); } A.dirty = true; return; }
    if (id == MICOFF) { bool v = A.voice; A.voice = false; A.meter = false; A.panel = NONE; startMic(); save(); toast(v ? L"Microphone off. Steady scrolling" : L"Microphone off"); return; }
    if (id >= MIC0 && id <= MIC9) { pickMic(id - MIC0); return; }
    if (id >= SCRIPT0 && id <= SCRIPT31) return openScript(library::top + id - SCRIPT0); if (id >= DROP0 && id <= DROP31) { A.dirty = true; return dropScript(library::top + id - DROP0); }
    if (id >= FILE0 && id <= FILE31) { if (size_t(id - FILE0) < docs.size()) { std::wstring p = docs[id - FILE0].path; showFile(p); } return; }
    switch (id) {
    case RESET: motion::set(SPIN_KEY, 0); reset(); break; case THUMB0: case THUMB0 + 1: case THUMB0 + 2: case THUMB0 + 3: case THUMB4: if (size_t i = A.thumbTop + id - THUMB0; i < chapters.size()) { A.target = posY(A.sections[chapters[i].second].pos); A.dirty = true; } break; case PREV: skip(-1); break; case NEXT: skip(1); break; case PAPER4: A.paperId = 4; save(); break; case ZOOM: if (A.open) { ShowWindow(A.h, IsZoomed(A.h) ? SW_RESTORE : SW_MAXIMIZE); break; } setMode(A.mode == compat::MODE_COMPACT_BAR ? (compat::PresentationMode)std::clamp(A.modeBefore == compat::MODE_COMPACT_BAR ? 0 : A.modeBefore, 0, 2) : compat::MODE_COMPACT_BAR); break; case PLAY: play(); break; case PASTE: paste(); break; case SNAP: snap(); break; case LOCK: setLock(true); break; case HIDE: if (A.open) { ShowWindow(A.h, SW_MINIMIZE); break; } if (A.hideTold || !A.globalHotkeys) { setHidden(true); break; } A.hideTold = true; save(); toast(L"Hiding. Ctrl+Alt+H brings it back"); SetTimer(A.h, 5, 1800, nullptr); break;      // the first time, say how to get it back before it is gone
    case OPENFILE: chooseFile(); break; case LIBRARY: case KEYS: case RUN: A.panel = A.panel == id ? NONE : id; library::top = A.runTop = 0; if (id == LIBRARY) library::find(); break; case LIBNEW: startScript(); break;
    case PACE: if (const double p = rehearsal::last.pace(); p > 0) { A.wpm = std::clamp((float)std::round(p), WPM_MIN, WPM_MAX); A.length = 0; save(); toast(L"Speed set to " + std::to_wstring((int)A.wpm) + L" words a minute, as you spoke"); } break; case AGAIN: toStart(); play(); break;
    case UNAIDED: if (!D.want.empty()) { const std::wstring p = D.want; showPages(p, false); } break;
    case CLOSE: DestroyWindow(A.h); break; case FONT: case OPACITY: case SPEED: case SCRIPT: case SETTINGS: A.panel = A.panel == id || (id == SCRIPT && (A.panel == OPENFILE || A.panel == LIBRARY)) ? NONE : id; if (A.panel == SCRIPT) { findDocs(false); library::find(); } if (A.panel == SETTINGS && !keyNews.empty()) toast(keyNews); break;
    case LEFT_: case CENTER_: case RIGHT_: A.align = id - LEFT_; buildLayout(); A.log.record("info", "config", "Text alignment changed"); break;
    case SMALLER: case BIGGER: nudgeSize(id == BIGGER ? 2.f : -2.f); break;
    case SLOWER: case FASTER: A.wpm = std::clamp(A.wpm + (id == FASTER ? 5.f : -5.f), WPM_MIN, WPM_MAX); A.length = 0; break;
    case CLEARER: case DENSER: A.glass = std::clamp(std::round(A.glass * 10 + (id == DENSER ? 1 : -1)) / 10, GLASS_MIN, GLASS_MAX); break;
    case MIRROR: A.mirror = !A.mirror; A.log.record("info", "config", A.mirror ? "Mirror enabled" : "Mirror disabled"); break;
    case FLIP: A.flip = !A.flip; A.log.record("info", "config", A.flip ? "Flip enabled" : "Flip disabled"); break;
    case VOICE: setVoice(!A.voice); A.log.record("info", "config", A.voice ? "Follow my voice enabled" : "Follow my voice disabled"); break;
    case SLIDES: setSlides(!A.slides); A.log.record("info", "config", A.slides ? "PowerPoint notes enabled" : "PowerPoint notes disabled"); break;
    case CDOWN: A.countdown = !A.countdown; A.log.record("info", "config", A.countdown ? "Countdown enabled" : "Countdown disabled"); break;
    case WINMODE: pickMode(((int)A.mode + 1) % 3); break; case MODE0: case MODE0 + 1: case MODE2: pickMode(id - MODE0); break;
    case TOPMOST: A.alwaysOnTop = !A.alwaysOnTop; applyModeStyles(); save(); A.log.record("info", "config", A.alwaysOnTop ? "Always on top enabled" : "Always on top disabled"); toast(A.alwaysOnTop ? L"Stays above other windows" : L"Other windows can cover this one"); break;
    case HOTKEYS: A.globalHotkeys = !A.globalHotkeys; registerKeys(A.focus && A.writing); save(); A.log.record("info", "config", A.globalHotkeys ? "Global hotkeys enabled" : "Global hotkeys disabled"); toast(A.globalHotkeys ? L"Ctrl+Alt shortcuts are on" : L"Ctrl+Alt shortcuts are off"); break;
    case FOCUSPAUSE: A.pauseOnFocusLoss = !A.pauseOnFocusLoss; save(); A.log.record("info", "config", A.pauseOnFocusLoss ? "Pause on focus loss enabled" : "Pause on focus loss disabled"); toast(A.pauseOnFocusLoss ? L"Pauses when another window gets the keyboard" : L"Goes on when another window gets the keyboard"); break;
    case DIAGLOG: A.log.setEnabled(!A.log.isEnabled()); A.log.record("info", "config", "Diagnostics logging enabled"); syncDiagSnapshot(); toast(A.log.isEnabled() ? L"Keeping a log for a problem report. It stays on this PC" : L"Log stopped"); break;
    case DIAGEXP: {
        bool was = A.log.isEnabled();
        if (!was) A.log.setEnabled(true);
        syncDiagSnapshot();
        std::wstring d = dataDir();
        bool okJson = A.log.exportJsonFile(d + L"\\diagnostics.json");
        bool okCsv = A.log.exportCsvFile(d + L"\\diagnostics.csv");
        if (!was) A.log.setEnabled(false);
        toast(okJson && okCsv ? L"Report saved in %LOCALAPPDATA%\\Teleprompter" : L"The report could not be saved");
        break;
    }
    case DIAGCLEAR: {
        A.log.clearEvents();
        bool ok = diag::Logger::deleteDiagnosticsFiles(dataDir());
        toast(ok ? L"Log and reports deleted" : L"Some report files could not be deleted");
        break;
    }
    default: if (id >= WRITE) writeAct(id); break;
    }
    if (id >= INK0 && id <= INK4) A.inkId = id - INK0; if (id >= PAPER0 && id <= PAPER3) A.paperId = id - PAPER0; if (id >= LEFT_ && id <= PAPER3) save();
    A.dirty = true;
}
static void goTo(float x, float y) {      // continue from the clicked line
    if (concealed() || !script) return; if (A.mirror) x = W() - x; if (A.flip) y = A.area.top + A.area.bottom - y; BOOL in, tr; DWRITE_HIT_TEST_METRICS m; if (SUCCEEDED(script->HitTestPoint(x - A.textX, y - A.textY + A.scroll, &tr, &in, &m))) {
        if (A.slides && !A.playing && !D.live) for (size_t i = 0; i < A.sections.size() && i < onScript.size(); i++) if (size_t p = A.text.find(NO_NOTES, A.sections[i].pos); p != std::wstring::npos && m.textPosition >= p && m.textPosition <= p + wcslen(NO_NOTES) && (i + 1 == A.sections.size() || p < A.sections[i + 1].pos)) return beginWrite(onScript[i]);
        A.target = std::clamp(m.top, 0.f, A.layoutH); A.dirty = true; }
}
static void rescue() {      // a monitor that was unplugged must not take the window with it
    if (IsIconic(A.h) || IsZoomed(A.h)) return;      // Windows looks after those
    bool moved = false;
    compat::clampWindowToWorkArea(A.h, MulDiv((int)MIN_W, A.dpi, 96), MulDiv((int)MIN_H, A.dpi, 96), moved);
    if (moved) {
        A.log.record("recovery", "display", "Window clamped back onto active monitor work area");
        toast(L"Moved back onto this screen");
    }
}
static const wchar_t* hintText(Id id) {
    switch (id) {
    case RESET: return L"Back to the start and clear the timer   Ctrl+Alt+R"; case WRITE: return L"Type your speaking points   Ctrl+Alt+W"; case DONE: return L"Back to reading   Esc"; case HEADING: return L"Make this line a section title"; case BULLET: return L"Make this line a speaking point"; case CUE: return L"Add a note to yourself. It is not counted as spoken"; case FRESH: return L"Start a new script. This one stays under File, My scripts"; case LIBRARY: return L"Every script you wrote or pasted here"; case LIBNEW: return L"An empty page. The script that is open stays in this list"; case KEYS: return L"Every shortcut, and whether it works on this PC"; case RUN: return L"How long each section took the last time"; case PACE: return L"Sets the speed to how fast you really spoke"; case AGAIN: return L"From the first line, with the timer at zero";
    case SLIDE_NEXT: return isSlides() ? L"Next slide   Ctrl+Enter" : L"Next page   Ctrl+Enter"; case SLIDE_PREV: return isSlides() ? L"Previous slide   Ctrl+Page Up" : L"Previous page   Ctrl+Page Up"; case SLIDE_WORDS: return L"Starts you off with the largest lines on the slide"; case SLIDE_SCRIPT: return L"Puts the script of this app on the slides. You see where it goes first"; case SLIDE_BACK: return L"Shows the notes that are in the PowerPoint file";
    case UNDO: return L"Undo   Ctrl+Z"; case REDO: return L"Redo   Ctrl+Y"; case TALK: return L"Opening, three points, close"; case REPORT: return L"Question, finding, evidence, recommendation, next step"; case DECK: return L"One place to write for each slide of the open deck"; case MIC: return micOn() ? L"Choose the microphone   Ctrl+Alt+M turns this on and off" : L"See if your microphone hears you   Ctrl+Alt+M"; case MICOFF: return L"Stop listening to the microphone";
    case SCRIPT: return L"Choose your file, paste a text or write your own points"; case SETTINGS: return L"Window, shortcuts and problem report"; case OPENFILE: return L"It opens in its own app, and you add what you want to say here"; case UNAIDED: return L"Gives you a place for each slide without waiting"; case READFILE: return L"The words of the document are what moves here. Its pages are not kept apart"; case FONT: return L"Size, margins and alignment"; case OPACITY: return L"Colours, background, mirror and flip"; case SPEED: return L"Speed, talk length, follow my voice and countdown";
    case SMALLER: return L"Smaller text   Ctrl+Alt+Minus, or Ctrl and the mouse wheel"; case BIGGER: return L"Bigger text   Ctrl+Alt+Plus, or Ctrl and the mouse wheel"; case SLOWER: return L"Slower"; case FASTER: return L"Faster"; case CLEARER: return L"Clearer glass: see more of what is behind"; case DENSER: return L"Darker glass: see less of what is behind";
    case MIRROR: return L"Left to right, for a glass teleprompter"; case FLIP: return L"Upside down, for a glass teleprompter"; case VOICE: return L"Read any line you can see and the script follows. Talk freely and it waits. Audio stays on this PC   Ctrl+Alt+V"; case SLIDES: return A.slides ? L"Go back to the script you had before   Ctrl+Alt+N" : L"Shows the notes of the slide you are on   Ctrl+Alt+N"; case CDOWN: return L"Count 3, 2, 1 before the script starts";
    case MODE0: return L"For slides and calls: floats above them and leaves them the keyboard"; case MODE0 + 1: return L"Like other apps: on the taskbar, and others can see it"; case MODE2: return L"A low strip that covers less of your slides"; case TOPMOST: return L"Other windows cannot cover this one"; case HOTKEYS: return L"The Ctrl+Alt keys listed below, from any app"; case FOCUSPAUSE: return L"Stops when another window gets the keyboard"; case DIAGLOG: return L"Notes what the app does, without your words. Stays on this PC"; case DIAGEXP: return L"Saves the log as files that you can send to support"; case DIAGCLEAR: return L"Deletes the log and the saved reports";
    case PLAY: return L"Play or pause   Ctrl+Alt+Space"; case BODY: return A.playing ? nullptr : L"Click a line to continue from there"; case PASTE: return A.writing ? L"Paste here   Ctrl+V" : L"Use the copied text as the script"; case SNAP: return L"Park under the camera   Ctrl+Alt+C"; case LOCK: return L"Let clicks pass through   Ctrl+Alt+L";
    case HUSH: return L"Stays out of screen shares, recordings and screenshots"; case OPENLY: return L"An ordinary window: on the taskbar, and in every share and screenshot";
    case HIDE: if (A.open) return L"Minimize to the taskbar"; return L"Out of your own sight too, and back   Ctrl+Alt+H"; case CLOSE: return L"Close VeilPrompter"; case PREV: return A.byPoint ? L"Previous point   Ctrl+Alt+Up" : A.sections.size() > 1 ? L"Previous section   Ctrl+Alt+Page Up" : L"Back a few lines"; case NEXT: return A.byPoint ? L"Next point   Ctrl+Alt+Down" : A.sections.size() > 1 ? L"Next section   Ctrl+Alt+Page Down" : L"On a few lines"; case ZOOM: if (A.open) return L"As large as the screen, and back"; return A.mode == compat::MODE_COMPACT_BAR ? L"Back to the full size" : L"Small: a low strip over your slides"; case PAPER4: return THEMES[4].name;
    default: if (id >= DROP0 && id <= DROP31) return L"Delete this script from this PC"; return id == INK0 && THEMES[A.paperId].light > 0 ? L"Black" : id >= INK0 && id <= INK4 ? INKS[id - INK0].name : id >= PAPER0 && id <= PAPER3 ? THEMES[id - PAPER0].name : nullptr;
    }
}

static std::wstring hintFor(Id id) {      // a shortcut that is switched off is not offered
    const wchar_t* t = hintText(id); std::wstring h = t ? t : L""; if (!A.globalHotkeys) if (size_t k = h.find(L"   Ctrl+Alt"); k != std::wstring::npos) h.resize(k); return h;
}

// ---------- drawing ----------
static void loadBrand() {
    static bool tried = false; if (tried) return; tried = true;
    ComPtr<IDWriteFactory5> f; if (FAILED(dw.As(&f))) return; static ComPtr<IDWriteInMemoryFontFileLoader> loader; if (FAILED(f->CreateInMemoryFontFileLoader(&loader)) || FAILED(f->RegisterFontFileLoader(loader.Get()))) return;
    ComPtr<IDWriteFontSetBuilder1> b; if (FAILED(f->CreateFontSetBuilder(&b))) return; int n = 0;
    for (int id = 240; id < 244; id++) {
        HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA); HGLOBAL loaded = found ? LoadResource(nullptr, found) : nullptr; void* data = loaded ? LockResource(loaded) : nullptr; if (!data) continue;
        ComPtr<IDWriteFontFile> file; if (SUCCEEDED(loader->CreateInMemoryFontFileReference(f.Get(), data, SizeofResource(nullptr, found), nullptr, &file)) && SUCCEEDED(b->AddFontFile(file.Get()))) n++;
    }
    ComPtr<IDWriteFontSet> set; ComPtr<IDWriteFontCollection1> c; if (n == 4 && SUCCEEDED(b->CreateFontSet(&set)) && SUCCEEDED(f->CreateFontCollectionFromFontSet(set.Get(), &c))) c.As(&brand);
}
static bool hasFont(const wchar_t* n) { ComPtr<IDWriteFontCollection> c; dw->GetSystemFontCollection(&c); UINT32 i; BOOL e = FALSE; c->FindFamilyName(n, &i, &e); return e; }
static bool initGraphics() {
#ifdef CAPTURE_CONTROL
    if (testFailInit > 0) { testFailInit--; return false; }
#endif
    compat::DxgiAdapterSummary dxSum = compat::inspectDxgiAdapters();
    A.dxgiAdapter = dxSum.primaryDescription;
    A.dxgiAdapterCount = dxSum.adapterCount;
    A.dxgiSoftwareAdapter = dxSum.primaryIsSoftware;
    UINT fl = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, fl, nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr);
    if (SUCCEEDED(hr)) {
        A.gfxBackend = L"D3D11_HARDWARE";
    } else {
        A.log.record("warning", "graphics", "Hardware D3D11 device failed; trying WARP software adapter", 0, hr);
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, fl, nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr);
        if (FAILED(hr)) { A.log.record("error", "graphics", "WARP D3D11 device creation failed", 0, hr); return false; }
        A.gfxBackend = L"D3D11_WARP";
    }
    ComPtr<IDXGIDevice> xd; d3d.As(&xd);
    // Direct2D now and then waits for all finished frames while it draws text. With one frame queued and a third buffer that is no wait at all; before, it was three refreshes, which showed as a jerk.
    { ComPtr<IDXGIDevice1> x1; if (SUCCEEDED(xd.As(&x1))) x1->SetMaximumFrameLatency(1); }
    ComPtr<IDXGIAdapter> ad; xd->GetAdapter(&ad); ComPtr<IDXGIFactory2> xf; ad->GetParent(IID_PPV_ARGS(&xf)); RECT r; GetClientRect(A.h, &r);
    DXGI_SWAP_CHAIN_DESC1 d{}; d.Width = std::max(1L, r.right); d.Height = std::max(1L, r.bottom); d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = BUFFERS; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    if (FAILED(hr = xf->CreateSwapChainForComposition(d3d.Get(), &d, nullptr, &chain))) { A.log.record("error", "graphics", "CreateSwapChainForComposition failed", 0, hr); return false; }
    if (FAILED(hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), nullptr, (void**)d2f.ReleaseAndGetAddressOf()))) { A.log.record("error", "graphics", "D2D1CreateFactory failed", 0, hr); return false; }
    if (FAILED(hr = d2f->CreateDevice(xd.Get(), &d2d)) || FAILED(hr = d2d->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc)) || FAILED(hr = dc->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &br)) || FAILED(hr = dc->CreateSolidColorBrush(D2D1::ColorF(1, .78f, .38f), &amberBr))) { A.log.record("error", "graphics", "Direct2D device creation failed", 0, hr); return false; }
    gradInkId = -1; scriptGrad.Reset(); amberGrad.Reset(); gradScriptDirty = true;
    if (FAILED(hr = DCompositionCreateDevice(xd.Get(), __uuidof(IDCompositionDevice), (void**)comp.ReleaseAndGetAddressOf()))) { A.log.record("error", "graphics", "DCompositionCreateDevice failed", 0, hr); return false; }
    if (FAILED(hr = comp->CreateTargetForHwnd(A.h, TRUE, &compTarget)) || FAILED(hr = comp->CreateVisual(&visual))) { A.log.record("error", "graphics", "DirectComposition target creation failed", 0, hr); return false; }
    visual->SetContent(chain.Get()); compTarget->SetRoot(visual.Get()); comp->Commit();
    if (!dw) DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)dw.ReleaseAndGetAddressOf());
    loadBrand(); uiFont = brand ? L"Outfit" : hasFont(L"Segoe UI Variable Text") ? L"Segoe UI Variable Text" : L"Segoe UI"; iconFont = hasFont(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
    auto mk = [&](ComPtr<IDWriteTextFormat>& f, const std::wstring& fam, float sz, DWRITE_FONT_WEIGHT w, DWRITE_TEXT_ALIGNMENT al) { dw->CreateTextFormat(fam.c_str(), fam == uiFont ? brand.Get() : nullptr, w, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, sz, L"", &f); f->SetTextAlignment(al); f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); };
    mk(fUi, uiFont, 13, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_LEADING); mk(fSmall, uiFont, 12, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_LEADING); mk(fUiBold, uiFont, 13, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); mk(fIcon, iconFont, 16, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
    mk(fClock, uiFont, 27, DWRITE_FONT_WEIGHT_EXTRA_BOLD, DWRITE_TEXT_ALIGNMENT_TRAILING); mk(fBig, uiFont, 32, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); mk(fTimer, uiFont, 15, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_TRAILING); mk(fNotice, uiFont, 17, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER); fNotice->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
    { ComPtr<IDWriteInlineObject> dots; DWRITE_TRIMMING t{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0}; dw->CreateEllipsisTrimmingSign(fUi.Get(), &dots); fUi->SetTrimming(&t, dots.Get()); fSmall->SetTrimming(&t, dots.Get()); } return true;      // a long name ends in dots
}
static void paintText(); static void dropLook();
static void dropGraphics() {      // everything that belongs to the lost device; whatever is left behind would make the next frame fail
    dropLook(); scriptGrad.Reset(); saidGrad.Reset(); freshGrad.Reset(); amberGrad.Reset(); amberBr.Reset(); br.Reset(); dc.Reset(); d2d.Reset(); d2f.Reset(); visual.Reset(); compTarget.Reset(); comp.Reset(); chain.Reset(); d3d.Reset();
}
static void recoverGraphics() {      // after a failure the timer tries again, and after the fifth the app closes
    dropGraphics(); A.dirty = true;
    if (initGraphics()) { A.gfxFailCount = 0; paintText(); A.log.record("recovery", "graphics", "D3D11/D2D graphics pipeline recovered"); return; }
    dropGraphics(); A.gfxFailCount++; A.lastGfxRetry = GetTickCount64();
    A.log.record("error", "graphics", "Graphics pipeline could not be recreated");
    if (A.gfxFailCount >= 5) DestroyWindow(A.h);
}
// A theme is a sheet of tinted glass: a colour at the top and at the bottom, two soft lights in it, and one accent. The accent is kept
// for what matters: the play button, headings and the reading mark. Everything else is the text colour at some strength.
static Theme T = THEMES[0]; static int themeVersion = 1; static bool themeSet = false;
static float ga = 1;      // everything is drawn this much there: for fading a part, or the whole window, in and out
static D2D1::Matrix3x2F world = D2D1::Matrix3x2F::Identity();
static ComPtr<ID2D1LinearGradientBrush> fillBr; static ComPtr<ID2D1RadialGradientBrush> glowBr, lightBr; static ComPtr<ID2D1Bitmap1> pane; static ComPtr<ID2D1BitmapBrush> noise; static ComPtr<ID2D1StrokeStyle> roundLine;
static ComPtr<ID2D1LinearGradientBrush> shade; static ComPtr<ID2D1RoundedRectangleGeometry> sheetIs;
static int brushVersion = 0; static struct { float w, h, alpha; UINT dpi; int version; } paneIs{};
enum Key { APPEAR = 1, CONTENT = 3, TOP_, CALM, HUD_, TIP_, LIGHTS, NEAR_, SEEKING, GEAR, SPIN = SPIN_KEY, MORPH, PICK, LINE_, CLEAR_, GRIPS, TABS = 20, MODES = 30, ALIGNS = 40, WRITES = 50, OPEN_ = 60, SPOKEN = 70, SPOKEN_ON, SPOKEN_R, SPOKEN_T, HEAT = 1000, PRESS = 2000, FLIPPED = 3000, VALUE = 4000, RING = 5000 };

static float mix(float a, float b, float t) { return a + (b - a) * t; }
static Rgb mix(Rgb a, Rgb b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), mix(a.a, b.a, t)}; }
static float clear_ = 0;      // 0: the sheet of the theme, 1: clear glass, while the script runs
static bool glassy() { return A.playing && !A.writing && !concealed(); }
static const Theme& aim() { return glassy() ? CLEAR : THEMES[A.paperId]; }
static bool blendTheme() {      // a new theme flows in, colour by colour
    const Theme& to = aim(); if (!themeSet || !motion::on) { bool same = themeSet && T.name == to.name; T = to; themeSet = true; if (!same) themeVersion++; return false; }
    if (T.name == to.name) return false;
    float k = 1 - std::exp(-motion::dt * 11), far_ = 0; Rgb *a[] = {&T.top, &T.low, &T.glowA, &T.glowB, &T.acc, &T.fillA, &T.fillB, &T.onFill}; const Rgb* b[] = {&to.top, &to.low, &to.glowA, &to.glowB, &to.acc, &to.fillA, &to.fillB, &to.onFill};
    const int parts = A.stage ? 4 : 8;      // beside the coloured block the accent belongs to the section
    for (int i = 0; i < parts; i++) { *a[i] = mix(*a[i], *b[i], k); far_ = std::max({far_, std::fabs(a[i]->r - b[i]->r), std::fabs(a[i]->g - b[i]->g), std::fabs(a[i]->b - b[i]->b)}); }
    T.light = mix(T.light, to.light, k); themeVersion++; if (far_ < .006f && std::fabs(T.light - to.light) < .006f) { const Rgb c[4] = {T.acc, T.fillA, T.fillB, T.onFill}; T = to; if (A.stage) { T.acc = c[0]; T.fillA = c[1]; T.fillB = c[2]; T.onFill = c[3]; } } else motion::moving = true; return true;
}
static void dropHalo(); static void dropArt(); static int accVersion = 0;
static void dropLook() { shade.Reset(); sheetIs.Reset(); fillBr.Reset(); glowBr.Reset(); lightBr.Reset(); pane.Reset(); noise.Reset(); roundLine.Reset(); brushVersion = 0; paneIs = {}; dropArt(); dropHalo(); }
static void lookBrushes() {
    static int accWas; if (brushVersion == themeVersion && accWas == accVersion && fillBr) return; brushVersion = themeVersion; accWas = accVersion;
    auto stops = [&](Rgb a, Rgb b) { D2D1_GRADIENT_STOP s[2] = {{0, a}, {1, b}}; ComPtr<ID2D1GradientStopCollection> c; dc->CreateGradientStopCollection(s, 2, &c); return c; };
    auto soft = [&](Rgb a) { D2D1_GRADIENT_STOP s[4]; const float at[] = {0, .35f, .7f, 1}, much[] = {1, .55f, .14f, 0}; for (int i = 0; i < 4; i++) { s[i] = {at[i], a}; s[i].color.a = much[i]; } ComPtr<ID2D1GradientStopCollection> c; dc->CreateGradientStopCollection(s, 4, &c); return c; };
    fillBr.Reset(); glowBr.Reset(); lightBr.Reset(); auto p = D2D1::Point2F(0, 0);
    dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(p, D2D1::Point2F(0, 1)), stops(T.fillA, T.fillB).Get(), &fillBr);
    dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(p, p, 1, 1), soft(T.fillB).Get(), &glowBr); dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(p, p, 1, 1), soft({1, 1, 1, 1}).Get(), &lightBr);
    if (amberBr) amberBr->SetColor(T.acc);
}
static ID2D1SolidColorBrush* ink(float r, float g, float b, float a = 1) { br->SetColor(D2D1::ColorF(r, g, b, a * ga)); return br.Get(); }
static ID2D1SolidColorBrush* ink(Rgb c, float a = 1) { return ink(c.r, c.g, c.b, c.a * a); }
static Rgb inkOf(int i); static Rgb tone(Rgb onDark, Rgb onLight) { return mix(onDark, onLight, T.light); }
static Rgb inkOf(int i) { return tone(INKS[i].onDark, INKS[i].onLight); }
static ID2D1SolidColorBrush* fg(float a) { return ink(tone({1, 1, 1, a}, {.06f, .06f, .09f, a})); }      // the text colour of the theme
static ID2D1SolidColorBrush* acc(float a = 1) { return ink(T.acc, a); }
static ID2D1Brush* fill(D2D1_RECT_F r, float a = 1) { fillBr->SetStartPoint(D2D1::Point2F(r.left, r.top)); fillBr->SetEndPoint(D2D1::Point2F(r.left + (r.right - r.left) * .3f, r.bottom)); fillBr->SetOpacity(a * ga); return fillBr.Get(); }
static ID2D1Brush* glow(ID2D1RadialGradientBrush* b, D2D1_POINT_2F c, float rx, float ry, float a) { b->SetCenter(c); b->SetRadiusX(rx); b->SetRadiusY(ry); b->SetOpacity(a * ga); return b; }
static D2D1_ROUNDED_RECT round(D2D1_RECT_F r, float k) { return D2D1::RoundedRect(r, k, k); }
static D2D1_POINT_2F mid(D2D1_RECT_F r) { return D2D1::Point2F((r.left + r.right) / 2, (r.top + r.bottom) / 2); }
struct Fade { float was = ga; explicit Fade(float a) { ga *= std::clamp(a, 0.f, 1.f); } ~Fade() { ga = was; } };
struct Place { D2D1::Matrix3x2F was = world; explicit Place(D2D1::Matrix3x2F m) { world = m * world; dc->SetTransform(world); } ~Place() { world = was; dc->SetTransform(world); } };
static D2D1::Matrix3x2F scaled(float s, D2D1_POINT_2F c, float dy = 0) { return D2D1::Matrix3x2F::Scale(s, s, c) * D2D1::Matrix3x2F::Translation(0, dy); }
static float heat(Id id) { return motion::to(HEAT + id, A.hover == id ? 1.f : 0.f, .24f); }
static float pressed(Id id) { return motion::to(PRESS + id, A.press == id ? 1.f : 0.f, .32f, .38f); }
static void label(const std::wstring& t, IDWriteTextFormat* f, D2D1_RECT_F r, ID2D1Brush* b) { dc->DrawText(t.c_str(), (UINT32)t.size(), f, r, b, D2D1_DRAW_TEXT_OPTIONS_CLIP); }
static void leading(const std::wstring& t, D2D1_RECT_F r, ID2D1Brush* b) { fUiBold->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); label(t, fUiBold.Get(), r, b); fUiBold->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); }
static void trailing(const std::wstring& t, D2D1_RECT_F r, ID2D1Brush* b) { fUi->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); label(t, fUi.Get(), r, b); fUi->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); }
static float wideOf(const std::wstring& t, IDWriteTextFormat* f) { ComPtr<IDWriteTextLayout> l; if (FAILED(dw->CreateTextLayout(t.c_str(), (UINT32)t.size(), f, 4000, 40, &l))) return 0; DWRITE_TEXT_METRICS m{}; l->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); l->GetMetrics(&m); return m.widthIncludingTrailingWhitespace; }
static void shape(std::initializer_list<D2D1_POINT_2F> p, ID2D1Brush* b, float soft) {      // a filled shape with rounded corners
    ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> s; if (FAILED(d2f->CreatePathGeometry(&g)) || FAILED(g->Open(&s))) return; s->BeginFigure(*p.begin(), D2D1_FIGURE_BEGIN_FILLED); for (auto q = p.begin() + 1; q != p.end(); q++) s->AddLine(*q); s->EndFigure(D2D1_FIGURE_END_CLOSED); if (FAILED(s->Close())) return;
    if (!roundLine) d2f->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &roundLine);
    dc->FillGeometry(g.Get(), b); dc->DrawGeometry(g.Get(), b, soft, roundLine.Get());
}
static void arc(D2D1_POINT_2F c, float r, float part, ID2D1Brush* b, float thick) {      // clockwise from the top
    part = std::clamp(part, .001f, .999f); float a = part * 6.2831853f; ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> s; if (FAILED(d2f->CreatePathGeometry(&g)) || FAILED(g->Open(&s))) return;
    s->BeginFigure(D2D1::Point2F(c.x, c.y - r), D2D1_FIGURE_BEGIN_HOLLOW); s->AddArc(D2D1::ArcSegment(D2D1::Point2F(c.x + r * std::sin(a), c.y - r * std::cos(a)), D2D1::SizeF(r, r), 0, D2D1_SWEEP_DIRECTION_CLOCKWISE, part > .5f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL)); s->EndFigure(D2D1_FIGURE_END_OPEN); if (SUCCEEDED(s->Close())) dc->DrawGeometry(g.Get(), b, thick, roundLine.Get());
}
static float corner() { return IsZoomed(A.h) ? 0.f : 32.f; }      // filling the screen it is square, or the desktop would show in the corners
static ID2D1Geometry* sheetShape(float w, float h) {      // the outline of the window
    static float gw, gh, gx; auto& g = sheetIs; const float x = X0(); if (!g || gw != w || gh != h || gx != x) { gw = w; gh = h; gx = x; g.Reset(); d2f->CreateRoundedRectangleGeometry(D2D1::RoundedRect(D2D1::RectF(1 - x, 1, w - 1, h - 1), 32, 32), &g); }
    return g.Get();
}
static float sheetAlpha() { return mix(A.alpha, A.glass, clear_); }
static void paintPane(float w, float h) {      // the sheet itself, drawn once and kept, because its lights and grain are the same in every frame
    auto all = round(D2D1::RectF(.5f, .5f, w - .5f, h - .5f), corner()); auto stops = [&](std::initializer_list<D2D1_GRADIENT_STOP> s) { ComPtr<ID2D1GradientStopCollection> c; dc->CreateGradientStopCollection(s.begin(), (UINT32)s.size(), &c); return c; };
    auto line = [&](D2D1_POINT_2F a, D2D1_POINT_2F b, std::initializer_list<D2D1_GRADIENT_STOP> s) { ComPtr<ID2D1LinearGradientBrush> g; dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(a, b), stops(s).Get(), &g); return g; };
    auto light = [&](D2D1_POINT_2F c, float rx, float ry, Rgb q) { Rgb none = q, half = q; none.a = 0; half.a = q.a * .4f; ComPtr<ID2D1RadialGradientBrush> g; dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(c, D2D1::Point2F(0, 0), rx, ry), stops({{0, q}, {.5f, half}, {1, none}}).Get(), &g); if (g) dc->FillRoundedRectangle(all, g.Get()); };
    Rgb top = T.top, low = T.low; top.a = low.a = sheetAlpha(); dc->Clear(D2D1::ColorF(0, 0, 0, 0)); auto body = line(D2D1::Point2F(0, 0), D2D1::Point2F(w * .15f, h), {{0, top}, {1, low}}); if (body) dc->FillRoundedRectangle(all, body.Get());
    light(D2D1::Point2F(w * .08f, -h * .10f), w * .55f, h * .95f, T.glowA); light(D2D1::Point2F(w * .95f, h * 1.12f), w * .55f, h * .95f, T.glowB);
    if (!noise) {      // a fine grain, as frosted glass has. It also hides the steps that a dark, slow gradient would show
        std::vector<UINT32> px(128 * 128); UINT32 r = 2463534242u; for (auto& p : px) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; UINT32 a = r % 7; p = r >> 16 & 1 ? a << 24 | a << 16 | a << 8 | a : a << 24; }
        ComPtr<ID2D1Bitmap> b; if (SUCCEEDED(dc->CreateBitmap(D2D1::SizeU(128, 128), px.data(), 512, D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), (float)A.dpi, (float)A.dpi), &b))) dc->CreateBitmapBrush(b.Get(), D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP), &noise);
    }
    if (noise) dc->FillRoundedRectangle(all, noise.Get());
    const float L = T.light; auto sheen = line(D2D1::Point2F(0, 0), D2D1::Point2F(0, 46), {{0, {1, 1, 1, mix(.05f, .55f, L)}}, {1, {1, 1, 1, 0}}}); if (sheen) dc->FillRoundedRectangle(all, sheen.Get());
    // the edge: bright where the light meets it, at the top left, and again where it leaves, at the bottom right
    if (L > .02f) { br->SetColor(D2D1::ColorF(0, 0, 0, .16f * L)); dc->DrawRoundedRectangle(all, br.Get(), 1); }
    auto wide = line(D2D1::Point2F(0, 0), D2D1::Point2F(w, h), {{0, {1, 1, 1, .16f}}, {.4f, {1, 1, 1, .03f}}, {.7f, {1, 1, 1, .02f}}, {1, {1, 1, 1, .12f}}}); if (wide) dc->DrawRoundedRectangle(round(D2D1::RectF(2, 2, w - 2, h - 2), corner() - 1.5f), wide.Get(), 3);
    auto rim = line(D2D1::Point2F(0, 0), D2D1::Point2F(w, h), {{0, {1, 1, 1, mix(.62f, .95f, L)}}, {.35f, {1, 1, 1, mix(.16f, .60f, L)}}, {.65f, {1, 1, 1, mix(.10f, .40f, L)}}, {1, {1, 1, 1, mix(.42f, .90f, L)}}}); if (rim) dc->DrawRoundedRectangle(round(D2D1::RectF(1, 1, w - 1, h - 1), corner() - .5f), rim.Get(), 1);
}
static void sheet(float w, float h, ID2D1Image* back) {
    if (!pane || paneIs.w != w || paneIs.h != h || paneIs.alpha != sheetAlpha() || paneIs.dpi != A.dpi || paneIs.version != themeVersion) {
        auto size = D2D1::SizeU(std::max(1u, (UINT)std::lround(w * A.dpi / 96)), std::max(1u, (UINT)std::lround(h * A.dpi / 96)));
        if (!pane || pane->GetPixelSize().width != size.width || pane->GetPixelSize().height != size.height || paneIs.dpi != A.dpi) { pane.Reset(); dc->CreateBitmap(size, nullptr, 0, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), (float)A.dpi, (float)A.dpi), &pane); }
        if (!pane) return; auto at = world; dc->SetTransform(D2D1::Matrix3x2F::Identity()); dc->SetTarget(pane.Get()); paintPane(w, h); dc->SetTarget(back); dc->SetTransform(at); paneIs = {w, h, sheetAlpha(), A.dpi, themeVersion};
    }
    const float x0 = X0(); auto r = D2D1::RectF(-x0, 0, w - x0, h); dc->DrawBitmap(pane.Get(), &r, ga, D2D1_INTERPOLATION_MODE_LINEAR);
    // the edge lights up near the pointer
    float n = motion::to(NEAR_, A.hover != NONE && !A.playing ? 1.f : 0.f, .5f); if (n > .01f) dc->DrawRoundedRectangle(round(D2D1::RectF(1 - x0, 1, w - x0 - 1, h - 1), corner() - .5f), glow(lightBr.Get(), A.mouse, 190, 150, .75f * n), 1.4f);
}

// ---------- controls ----------
// One look for each kind of thing: a row of choices has one bright pill that slides to the chosen one, a switch is on or off, and a button does something.
static ID2D1SolidColorBrush* ground(float a) { return ink(1, 1, 1, mix(a, std::min(.62f, a * 6), T.light)); }      // the ground of a panel or a card: a lighter pane on both kinds of glass
static void hot(D2D1_RECT_F r, float k, Id id, float rest = 0) {      // the ground of a button, lit from where the pointer is
    float t = heat(id); if (rest + t < .01f) return; dc->FillRoundedRectangle(round(r, k), fg(rest + .09f * t)); if (t > .01f) dc->FillRoundedRectangle(round(r, k), glow(lightBr.Get(), A.mouse, 46, 46, t * (.16f + .22f * std::max(0.f, pressed(id)))));
}
static void iconButton(Id id, const wchar_t* t, float x, float cy, float w, bool on = false, float strength = .90f, float turn = 0) {
    auto r = D2D1::RectF(x, cy - 15, x + w, cy + 15); A.hits.push_back({id, D2D1::RectF(x, cy - 17, x + w, cy + 17)}); Place p(scaled(1 - .10f * pressed(id), mid(r))); hot(r, 15, id, on ? .16f : 0); Place q(D2D1::Matrix3x2F::Rotation(turn, mid(r))); label(t, fIcon.Get(), r, fg(strength));
}
static ID2D1SolidColorBrush* keyFill(float a = 1) { return ink(tone({.965f, .960f, .950f, a}, {.115f, .115f, .145f, a})); }      // the strongest thing on the window: the play button and the chosen tab
static ID2D1SolidColorBrush* keySign() { return ink(tone({.075f, .075f, .095f, 1}, {1, 1, 1, 1})); }
struct Tab { Id id; const wchar_t* t; float w; };
static float tabs(int key, const Tab* t, int n, float x, float cy, float tall, int active) {
    float wide = 6, y0 = cy - tall / 2, y1 = cy + tall / 2; for (int i = 0; i < n; i++) wide += t[i].w; auto all = D2D1::RectF(x, y0, x + wide, y1);
    dc->FillRoundedRectangle(round(all, tall / 2), fg(.075f)); dc->DrawRoundedRectangle(round(all, tall / 2), fg(.09f), 1);
    float l = x + 3, tx = 0, tw = 0; for (int i = 0; i < n; i++) { if (i == active) { tx = l - x; tw = t[i].w; } l += t[i].w; }
    bool away = motion::all[key + 2].x < .05f; float there = motion::to(key + 2, active >= 0 ? 1.f : 0.f, .28f); if (active >= 0 && away) { motion::set(key, tx); motion::set(key + 1, tw); }
    if (there > .01f) {      // the pill stretches a little while it travels, as a drop would
        float px = x + (active >= 0 ? motion::to(key, tx, .42f, .16f) : motion::all[key].x), pw = active >= 0 ? motion::to(key + 1, tw, .36f) : motion::all[key + 1].x, pull = std::min(12.f, std::fabs(motion::speed(key)) * .012f);
        auto r = D2D1::RectF(std::max(x + 3, px - pull / 2), y0 + 3 + pull * .12f, std::min(x + wide - 3, px + pw + pull / 2), y1 - 3 - pull * .12f); float k = (tall - 6) / 2; Fade f(there);
        if (T.light > .02f) dc->FillRoundedRectangle(round(D2D1::RectF(r.left, r.top + 1.5f, r.right, r.bottom + 1.5f), k), ink(0, 0, 0, .14f * T.light)); dc->FillRoundedRectangle(round(r, k), keyFill());
    }
    l = x + 3; for (int i = 0; i < n; i++) { auto r = D2D1::RectF(l, y0 + 3, l + t[i].w, y1 - 3); A.hits.push_back({t[i].id, D2D1::RectF(l, y0, l + t[i].w, y1)}); if (i != active) hot(r, (tall - 6) / 2, t[i].id); { Place p(scaled(1 - .06f * pressed(t[i].id), mid(r))); label(t[i].t, fUiBold.Get(), r, i == active ? keySign() : fg(.86f)); } l += t[i].w; }
    return x + wide + 10;
}
static float toggle(Id id, const wchar_t* t, float x, float cy, float w, bool on) {
    A.hits.push_back({id, D2D1::RectF(x, cy - 16, x + w, cy + 16)}); float p = motion::to(FLIPPED + id, on ? 1.f : 0.f, .34f, .22f), k = std::clamp(p, 0.f, 1.f), squeeze = 5 * std::clamp(pressed(id), 0.f, 1.f); auto r = D2D1::RectF(x, cy - 10.5f, x + 37, cy + 10.5f);
    dc->FillRoundedRectangle(round(r, 10.5f), fg((.20f + .08f * heat(id)) * (1 - k))); if (k > .01f) dc->FillRoundedRectangle(round(r, 10.5f), fill(r, k));
    float l = x + 2.5f + p * (16 - squeeze); auto knob = D2D1::RectF(l, cy - 8, l + 16 + squeeze, cy + 8); dc->FillRoundedRectangle(round(D2D1::RectF(knob.left, knob.top + 1.2f, knob.right, knob.bottom + 1.2f), 8), ink(0, 0, 0, .22f)); dc->FillRoundedRectangle(round(knob, 8), ink(1, 1, 1));
    label(t, fUi.Get(), D2D1::RectF(x + 45, cy - 14, x + w + 6, cy + 14), fg(.94f)); return x + w + 12;
}
static float pill(Id id, const wchar_t* t, float x, float cy, float w) {
    auto r = D2D1::RectF(x, cy - 14, x + w, cy + 14); A.hits.push_back({id, r}); Place p(scaled(1 - .06f * pressed(id), mid(r))); hot(r, 14, id, .11f); label(t, fUiBold.Get(), r, fg(.95f)); return x + w + 8;
}
static void prominent(Id id, D2D1_RECT_F r) {      // the one coloured button
    float t = heat(id), k = (r.bottom - r.top) / 2; auto c = mid(r); float wide = (r.right - r.left) / 2; dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c.x, c.y + 3), wide * 1.5f, k * 1.55f), glow(glowBr.Get(), D2D1::Point2F(c.x, c.y + 3), wide * 1.5f, k * 1.55f, .34f + .22f * t));
    dc->FillRoundedRectangle(round(r, k), fill(r)); if (t > .01f) dc->FillRoundedRectangle(round(r, k), ink(1, 1, 1, .16f * t)); dc->DrawRoundedRectangle(round(D2D1::RectF(r.left + .7f, r.top + .7f, r.right - .7f, r.bottom - .7f), k - .7f), ink(1, 1, 1, .34f), 1);
}
static float swatch(int id, Rgb c, float x, float cy, bool on) {
    auto p = D2D1::Point2F(x + 11, cy); A.hits.push_back({(Id)id, D2D1::RectF(x - 1.5f, cy - 15, x + 23.5f, cy + 15)}); float ring = motion::to(RING + id, on ? 1.f : A.hover == id ? .55f : 0.f, .32f, .3f); auto e = D2D1::Ellipse(p, 7.5f + .8f * ring, 7.5f + .8f * ring);
    dc->FillEllipse(e, ink(c)); dc->DrawEllipse(e, fg(.34f), 1); if (ring > .02f) dc->DrawEllipse(D2D1::Ellipse(p, 8 + 3.2f * ring, 8 + 3.2f * ring), on ? fg(ring) : fg(.6f * ring), 1.6f); return x + 25;
}
static void tile(D2D1_RECT_F r, Rgb a, Rgb b, const wchar_t* glyph) {      // a small coloured square with a picture, as app icons are
    float k = (r.bottom - r.top) * .28f; Rgb m = mix(a, b, .5f); dc->FillRoundedRectangle(round(r, k), ink(b)); dc->FillRoundedRectangle(round(D2D1::RectF(r.left, r.top, r.right, r.top + (r.bottom - r.top) * .62f), k), ink(m, .75f)); dc->FillRoundedRectangle(round(r, k), glow(lightBr.Get(), D2D1::Point2F(r.left + 4, r.top), 26, 22, .38f)); label(glyph, fIcon.Get(), r, ink(1, 1, 1));
}
static bool frost = false;      // the blur is there
static ULONGLONG openedAt = 0; static Id shownPanel = NONE;
static float arrives(int i) { if (!motion::on) return 1; float t = (GetTickCount64() - openedAt) / 1000.f - i * .035f, k = t <= 0 ? 0 : 1 - std::exp(-t * 13); if (k < .995f) { motion::moving = true; return k; } return 1; }      // the parts of a panel come one after another
struct Rise { Fade f; Place p; explicit Rise(int i) : f(arrives(i)), p(D2D1::Matrix3x2F::Translation(0, 9 * (1 - arrives(i)))) {} };

static bool E_deck(); static void layoutText();
#include "stage.h"
static void drawBand(float w, float h, float calm);

static const float MIC_HEAD = 56, MIC_ROW = 30;
static Rgb good() { return tone({.50f, .93f, .70f, 1}, {.03f, .42f, .22f, 1}); }
static Rgb bad() { return tone({1, .62f, .59f, 1}, {.74f, .11f, .09f, 1}); }
static Rgb warn() { return tone({1, .82f, .50f, 1}, {.56f, .32f, 0, 1}); }
static Rgb micTint(Verdict v) { return v >= BLOCKED && v <= DEAD ? bad() : v == CLIPPED || v == FAINT ? warn() : v == HEARS ? good() : tone({1, 1, 1, .80f}, {.06f, .06f, .09f, .80f}); }
static void wave(float x, float cy, int bars, float wide, float gap, float tall, Rgb c) {      // the last moments of sound, newest on the right
    for (int i = 0; i < bars; i++) { float h = std::max(wide, tall * meter.bar(bars - 1 - i)), l = x + i * (wide + gap); dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(l, cy - h / 2, l + wide, cy + h / 2), wide / 2, wide / 2), ink(c, .45f + .55f * (i + 1) / bars)); }
}
static void listRow(Id id, D2D1_RECT_F r) { A.hits.push_back({id, r}); hot(r, 9, id); }
static void bar(float w, float y, int first, int fit, int n) { if (fit >= n) return; float h = fit * MIC_ROW, k = h / n; dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(w - 21, y - h + k * first, w - 18, y - h + k * (first + fit)), 1.5f, 1.5f), fg(.40f)); }      // there are more: the wheel moves the list
static float drawMicPanel(float w, float bottom) {      // returns where the panel ends
    Says q = micSays(); mic::Scan s; { std::lock_guard<std::mutex> l(micLock); s = mics; } float cy = panelTop() + MIC_HEAD / 2, off = w - PAD - 82;
    { Rise a(0); pill(MICOFF, L"Turn off", off, cy, 82); wave(PAD, cy, 30, 3, 3, 36, micTint(q.v)); float x = PAD + 30 * 6 + 16; leading(q.head, D2D1::RectF(x, cy - 20, off - 8, cy), q.v == QUIET || q.v == STARTING ? fg(1) : ink(micTint(q.v))); const bool words = A.voice && listening && q.v == HEARS && !q.other && !V.heard.empty(); label(words ? L"Heard: " + V.heard : q.more, fUi.Get(), D2D1::RectF(x, cy, off - 8, cy + 20), q.other ? ink(warn()) : fg(.84f)); }
    int n = std::min((int)s.all.size() + 1, MIC9 - MIC0 + 1), fit = std::clamp((int)((bottom - panelTop() - 10 - MIC_HEAD) / MIC_ROW), 1, n); A.micTop = std::clamp(A.micTop, 0, n - fit); float y = panelTop() + MIC_HEAD;
    for (int i = A.micTop; i < A.micTop + fit; i++, y += MIC_ROW) {
        Rise a(1 + i - A.micTop); Id id = (Id)(MIC0 + i); auto r = D2D1::RectF(PAD - 8, y, w - PAD + 4, y + MIC_ROW); listRow(id, r);
        const mic::Device* d = i ? &s.all[i - 1] : nullptr; bool on = d ? d->id == A.micId : A.micId.empty() || s.missing; auto c = D2D1::Point2F(PAD + 7, y + MIC_ROW / 2); float k = motion::to(RING + id, on ? 1.f : 0.f, .3f, .3f); dc->DrawEllipse(D2D1::Ellipse(c, 6.5f, 6.5f), on ? acc() : fg(.55f), 1.5f); if (k > .02f) dc->FillEllipse(D2D1::Ellipse(c, 3.5f * k, 3.5f * k), acc());
        std::wstring name = d ? d->name : L"Automatic", tag = !d ? (s.use >= 0 && on ? L"Now " + s.all[s.use].name : L"The one your call uses") : d->muted ? L"Muted in Windows" : !d->by.empty() ? L"Used by " + d->by : d->standard ? L"Windows default" : L"";
        float split = d ? w - PAD - 150 : PAD + 110; label(name, fUi.Get(), D2D1::RectF(PAD + 24, y, split - 8, y + MIC_ROW), fg(on ? 1.f : .88f)); trailing(tag, D2D1::RectF(split, y, w - PAD - 4, y + MIC_ROW), d && d->muted ? ink(bad()) : d && !d->by.empty() ? ink(good()) : fg(.80f));
    }
    bar(w, y, A.micTop, fit, n); return y + 10;
}
static const Rgb ORANGE[2] = {{1, .62f, .36f, 1}, {.88f, .32f, .12f, 1}}, BLUE[2] = {{.42f, .70f, 1, 1}, {.13f, .42f, .92f, 1}}, VIOLET[2] = {{.74f, .58f, 1, 1}, {.46f, .30f, .90f, 1}}, GREEN[2] = {{.42f, .84f, .60f, 1}, {.08f, .56f, .36f, 1}}, RED[2] = {{1, .52f, .50f, 1}, {.84f, .20f, .22f, 1}}, GREY[2] = {{.62f, .66f, .74f, 1}, {.38f, .42f, .50f, 1}};
static void card(Id id, int picture, const wchar_t* title, const std::wstring& more, float x, float y, float w, bool on, int i) {
    auto r = D2D1::RectF(x, y, x + w, y + CARD); A.hits.push_back({id, r}); Rise a(i); float t = motion::to(HEAT + id, A.hover == id ? 1.f : 0.f, .38f, .32f); Place p(scaled(1 - .035f * pressed(id), mid(r))); dc->FillRoundedRectangle(round(r, 18), ground(.085f)); if (t > .01f) dc->FillRoundedRectangle(round(r, 18), fg(.05f * std::min(t, 1.f))); if (on) dc->DrawRoundedRectangle(round(r, 18), acc(), 1.8f);
    float text = picture >= 0 && art(picture, false) ? r.right - 46 : r.right - 6; { Place q(D2D1::Matrix3x2F::Rotation(-7 * t, D2D1::Point2F(r.right - 27, y + 18)) * D2D1::Matrix3x2F::Translation(0, -3 * t)); drawArt(picture, false, D2D1::Point2F(r.right - 27, y + 18), 46 + 5 * t); }      // the picture stands out of the card a little
    leading(title, D2D1::RectF(x + 13, y + 12, text, y + 38), fg(1)); label(more, fSmall.Get(), D2D1::RectF(x + 13, y + 42, r.right - 8, r.bottom - 7), fg(.84f));
}
static struct { ComPtr<ID2D1Bitmap1> soft; IDWriteTextLayout* of = nullptr; float top = 0, tall = 0, wide = 0, size = 0; UINT dpi = 0; ID2D1DeviceContext* by = nullptr; int version = -1; } halo;
static void dropHalo() { halo.soft.Reset(); halo.by = nullptr; }
static void makeHalo(float from, float tall, float wide, ID2D1Image* back) {      // the words once more, soft and dark, to lie under them on clear glass. Kept, because it changes only when the text does
    const float pad = 24; if (halo.soft && halo.version == scriptVersion && halo.by == dc.Get() && halo.size == A.size && halo.dpi == A.dpi && halo.wide == wide && from >= halo.top && from + tall <= halo.top + halo.tall) return;
    halo.soft.Reset(); halo.version = scriptVersion; halo.by = dc.Get(); halo.size = A.size; halo.dpi = A.dpi; halo.wide = wide; halo.tall = tall * 2; halo.top = std::max(-tall * .2f, from - tall * .2f);
    auto size = D2D1::SizeU((UINT)std::ceil((wide + 2 * pad) * A.dpi / 96), (UINT)std::ceil(halo.tall * A.dpi / 96)); auto kind = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), (float)A.dpi, (float)A.dpi);
    ComPtr<ID2D1Bitmap1> sharp, soft; ComPtr<ID2D1Effect> blur; if (FAILED(dc->CreateBitmap(size, nullptr, 0, kind, &sharp)) || FAILED(dc->CreateBitmap(size, nullptr, 0, kind, &soft)) || FAILED(dc->CreateEffect(CLSID_D2D1Shadow, &blur))) return;
    script->SetDrawingEffect(nullptr, DWRITE_TEXT_RANGE{0, (UINT32)A.text.size()}); gradScriptDirty = true; D2D1_MATRIX_3X2_F at; dc->GetTransform(&at); ComPtr<ID2D1SolidColorBrush> black; dc->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 1), &black); if (!black) return;
    dc->SetTransform(D2D1::Matrix3x2F::Identity()); dc->SetTarget(sharp.Get()); dc->Clear(D2D1::ColorF(0, 0, 0, 0)); dc->DrawTextLayout(D2D1::Point2F(pad, -halo.top), script.Get(), black.Get());
    blur->SetInput(0, sharp.Get()); blur->SetValue(D2D1_SHADOW_PROP_COLOR, D2D1::Vector4F(.01f, .01f, .02f, 1)); dc->SetTarget(soft.Get()); dc->Clear(D2D1::ColorF(0, 0, 0, 0));
    for (float wide_ : {.055f, .055f, .11f, .11f, .24f, .24f}) { blur->SetValue(D2D1_SHADOW_PROP_BLUR_STANDARD_DEVIATION, std::max(1.2f, A.size * wide_)); dc->DrawImage(blur.Get()); }      // tight and strong at the edge of a letter, wide and light around it
    dc->SetTarget(back); dc->SetTransform(at); halo.soft = soft;
}
static UINT32 wordEnd(UINT32 p) { while (p < A.text.size() && !voice::between(A.text[p])) p++; return p; }
static void colourSaid() {      // words that were said step back
    if (!saidGrad || !A.playing || !byWords()) return;
    for (size_t i = 0; i < V.said_.size() && i < V.pos.size(); i++) if (V.said_[i]) script->SetDrawingEffect(V.said_[i] == 1 ? freshGrad.Get() : saidGrad.Get(), DWRITE_TEXT_RANGE{V.pos[i], wordEnd(V.pos[i]) - V.pos[i]});
}
static int sayNow() { return std::clamp((int)(V.f.at + ahead()), 0, (int)V.pos.size() - 1); }
static void drawPlace(float top) {      // a soft pill in the colour of the section lies under the phrase to say next. It glides from phrase to phrase, and off the script it waits as an outline
    const int n = (int)V.pos.size(); if (!n || V.phrase.size() != V.pos.size()) return; const int a = V.phrase[sayNow()]; int b = a; while (b + 1 < n && V.phrase[b + 1] == a) b++;
    const UINT32 p0 = V.pos[a], p1 = wordEnd(V.pos[b]); DWRITE_HIT_TEST_METRICS m[8]; UINT32 rows = 0; if (FAILED(script->HitTestTextRange(p0, p1 - p0, 0, 0, m, 8, &rows)) || !rows) return;
    const float on = motion::to(SPOKEN_ON, offScript() && V.f.hits ? 0.f : 1.f, .45f), lh = A.size * 1.42f; static int was = -1; static float since = 0; if (was != a) { was = a; since = 0; } since += motion::dt; const float in = motion::on ? std::clamp(since / .22f, 0.f, 1.f) : 1;
    std::vector<D2D1_RECT_F> line; for (UINT32 i = 0; i < rows; i++) { auto& q = m[i]; if (!line.empty() && std::fabs(line.back().top - q.top) < 1) { line.back().left = std::min(line.back().left, q.left); line.back().right = std::max(line.back().right, q.left + q.width); } else line.push_back(D2D1::RectF(q.left, q.top, q.left + q.width, q.top + q.height)); }
    for (size_t i = 0; i < line.size(); i++) {
        auto q = line[i]; if (!i) { q.left = motion::to(SPOKEN, q.left, .32f, .08f); q.right = motion::to(SPOKEN_R, q.right, .26f, .08f); q.top = motion::to(SPOKEN_T, q.top, .28f); } const float k = i ? in : 1;
        auto box = round(D2D1::RectF(A.textX + q.left - A.size * .24f, top + q.top + lh * .06f, A.textX + q.right + A.size * .24f, top + q.top + lh * .97f), A.size * .36f); Rgb c = T.acc; dc->FillRoundedRectangle(box, ink(c, (.05f + .21f * on) * k)); dc->DrawRoundedRectangle(box, ink(c, (.40f + .45f * on) * k), 1.6f);
    }
}
static void docRow(int i, float y, float w) {      // one file: a small sheet in the colour of its app, its name, and where it is
    Id id = (Id)(FILE0 + i); listRow(id, D2D1::RectF(PAD - 8, y, w - PAD + 4, y + MIC_ROW)); const auto& n = docs[i].name;
    const Rgb* c = endsIn(n, {L".pdf"}) ? RED : endsIn(n, {L".doc", L".docx"}) ? BLUE : isDeck(n) ? ORANGE : GREY; { auto r = D2D1::RectF(PAD, y + 6, PAD + 15, y + MIC_ROW - 6); dc->FillRoundedRectangle(round(r, 4), ink(mix(c[0], c[1], .55f))); for (int k = 0; k < 3; k++) dc->FillRectangle(D2D1::RectF(r.left + 3.5f, r.top + 5 + k * 3.5f, r.right - (k == 2 ? 6.5f : 3.5f), r.top + 6.3f + k * 3.5f), ink(1, 1, 1, .95f)); }
    label(n, fUi.Get(), D2D1::RectF(PAD + 26, y, w - PAD - 130, y + MIC_ROW), fg(.95f)); trailing(docs[i].where, D2D1::RectF(w - PAD - 126, y, w - PAD - 4, y + MIC_ROW), docs[i].mine ? ink(good()) : fg(.80f));
}
static void drawChoices(float w) {      // one thing to press for whoever is here the first time, and two smaller ways without a file
    const float all = w - 2 * (PAD - 4), wide = std::floor(all * .48f), each = (all - wide - 20) / 2, y = panelTop() + 6; float x = PAD - 4; const bool deck = A.slides && !D.cards.empty();
    { Rise a(0); auto r = D2D1::RectF(x, y, x + wide, y + CARD); A.hits.push_back({OPENFILE, r}); const float t = heat(OPENFILE); Place p(scaled(1 - .025f * pressed(OPENFILE), mid(r))); auto c = mid(r); dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c.x, c.y + 6), wide * .62f, CARD * .95f), glow(glowBr.Get(), D2D1::Point2F(c.x, c.y + 6), wide * .62f, CARD * .95f, .26f + .18f * t));
        dc->FillRoundedRectangle(round(r, 18), fill(r)); if (t > .01f) dc->FillRoundedRectangle(round(r, 18), ink(1, 1, 1, .16f * std::min(t, 1.f))); dc->DrawRoundedRectangle(round(D2D1::RectF(r.left + .7f, r.top + .7f, r.right - .7f, r.bottom - .7f), 17.3f), ink(1, 1, 1, .34f), 1);
        { Place q(D2D1::Matrix3x2F::Rotation(-7 * t, D2D1::Point2F(r.right - 38, y + 30)) * D2D1::Matrix3x2F::Translation(0, -3 * t)); drawArt(DECK_ART, false, D2D1::Point2F(r.right - 38, y + 28), 60 + 5 * t); } fNotice->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        label(L"Choose your file", fNotice.Get(), D2D1::RectF(x + 18, y + 10, r.right - 72, y + 38), ink(T.onFill)); label(L"PowerPoint, Word, PDF or any other", fUi.Get(), D2D1::RectF(x + 18, y + 36, r.right - 72, y + 60), ink(T.onFill, .92f)); fNotice->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); }
    x += wide + 12; card(PASTE, CLIP_ART, L"Paste", L"The text you copied", x, y, each, false, 1); x += each + 8; card(WRITE, PENCIL_ART, deck ? isSlides() ? L"Slide notes" : L"Page notes" : L"Write", deck ? std::to_wstring(readySlides()) + L" of " + std::to_wstring(D.cards.size()) + L" ready" : L"Type your own points", x, y, each, false, 2);
    float ny = y + CARD + 4; { Rise a(3); const wchar_t* t = A.slides ? L"Back to my script" : A.deckOpen ? L"Use the open deck" : nullptr; float right = w - PAD + 4; if (t) { const float pw = wideOf(t, fUiBold.Get()) + 28; right -= pw; pill(SLIDES, t, right, ny + 14, pw); right -= 10; }
        if (otherScripts()) { right -= 96; pill(LIBRARY, L"My scripts", right, ny + 14, 96); right -= 10; }
        label(sample ? std::wstring(L"Pick a file from this PC. Then you add what you want to say for each slide or page") : L"Now: " + (A.slides ? !D.want.empty() ? L"waiting for " + leaf(D.want) : (isSlides() ? L"the notes of " : L"your points for ") + (D.name.empty() ? std::wstring(L"your deck") : leaf(D.name)) : A.path.empty() ? L"your own script, " + std::to_wstring(A.words) + L" words" : leaf(A.path)), fUi.Get(), D2D1::RectF(PAD, ny, right, ny + 28), fg(.86f)); }
    if (const int n = startRows()) { ny += 32; { Rise a(4); dc->DrawLine(D2D1::Point2F(PAD, ny), D2D1::Point2F(w - PAD, ny), fg(.10f), 1); label(docs[0].mine ? L"Go on with one of these" : L"Or one of your newest files", fSmall.Get(), D2D1::RectF(PAD, ny + 3, w - PAD, ny + 25), fg(.80f)); } ny += 26; for (int i = 0; i < n; i++, ny += MIC_ROW) { Rise a(5 + i); docRow(i, ny, w); } }
}
#include "panels.h"
static void drawWaiting(float w) {      // the deck was handed to PowerPoint, which can take a while and can stop to ask
    const double s = (GetTickCount64() - D.wantAt) / 1000.; const float y = panelTop() + 8, cy = y + 26; Rise a(0); auto c = D2D1::Point2F(PAD + 14, cy); if (motion::on && s < 25) motion::moving = true;
    for (int i = 0; i < 8; i++) { const float at = i * .7853982f; float lit = motion::on && s < 25 ? std::fmod(i / 8.f - (float)std::fmod(s, 1.) + 1, 1.f) : .5f; dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c.x + 10 * std::cos(at), c.y + 10 * std::sin(at)), 2.1f, 2.1f), ink(T.acc, .18f + .82f * lit * lit)); }
    const wchar_t* t = L"Write without PowerPoint"; const float pw = wideOf(t, fUiBold.Get()) + 28, x = w - PAD + 4 - pw; if (s > 4) { Rise b(1); pill(UNAIDED, t, x, cy, pw); }
    leading(L"Opening " + leaf(D.want), D2D1::RectF(PAD + 40, cy - 24, x - 10, cy), fg(1)); label(s < 6 ? L"PowerPoint is starting" : L"Is there a yellow bar in PowerPoint? Press Enable Editing there", fUi.Get(), D2D1::RectF(PAD + 40, cy, x - 10, cy + 24), fg(.86f));
}
static float drawDocs(float w, float bottom) {      // the newest documents, in this window because Windows' own file window would be seen in a shared screen
    float y = panelTop() + 2; label(!docsReady ? (A.decks ? L"Looking for your decks" : L"Looking for documents") : A.decks ? (docs.empty() ? L"Open your deck in PowerPoint, or drop the file on this window" : L"No deck is open. Press one to open it, or open yours in PowerPoint") : docs.empty() ? L"No Word, PDF or text files in Documents, Desktop or Downloads. Drop a file on this window" : L"Your newest documents. A file from another folder: drop it on this window", fUi.Get(), D2D1::RectF(PAD, y, w - PAD, y + 28), fg(.84f)); y += 30;
    int n = (int)docs.size(); if (!n) return y + 8; int fit = std::clamp((int)((bottom - y - 10) / MIC_ROW), 1, n); A.fileTop = std::clamp(A.fileTop, 0, n - fit);
    for (int i = A.fileTop; i < A.fileTop + fit; i++, y += MIC_ROW) {
        Rise a(1 + i - A.fileTop); docRow(i, y, w);
    }
    bar(w, y, A.fileTop, fit, n); return y + 10;
}
static void bubble(const std::wstring& t, float cx, float y, float w, float there, float from) {      // a dark note above everything, for hints and messages
    float wide = std::min(wideOf(t, fUi.Get()) + 28, w - 32), x = std::clamp(cx - wide / 2, 12.f, std::max(12.f, w - 12 - wide)); auto r = D2D1::RectF(x, y, x + wide, y + 28); Fade f(there); Place p(scaled(.94f + .06f * there, D2D1::Point2F(cx, y + 14), (1 - there) * from));
    dc->FillRoundedRectangle(round(D2D1::RectF(r.left - 1, r.top + 2, r.right + 1, r.bottom + 4), 15), ink(0, 0, 0, .22f)); dc->FillRoundedRectangle(round(r, 14), ink(.15f, .155f, .19f, .985f)); dc->DrawRoundedRectangle(round(r, 14), ink(1, 1, 1, .20f), 1); label(t, fUi.Get(), D2D1::RectF(x + 14, y, x + wide - 8, y + 28), ink(1, 1, 1));
}
static void drawTip(float w, float h) {      // says what a button does, next to the button and not at the other end of the window
    static Id last; static std::wstring t; if (A.hover != last) { last = A.hover; motion::set(TIP_, 0); } bool wait = GetTickCount64() - A.hoverAt < 430; if (A.press || A.used || A.hover == BODY || A.hover == NONE || wait) return;      // whoever pressed it knows what it does, and the hint would cover what it opened
    t = hintFor(A.hover); if (A.hover >= THUMB0 && A.hover <= THUMB4) { size_t i = A.thumbTop + A.hover - THUMB0; if (concealed() || i >= chapters.size()) return; t = A.sections[chapters[i].second].name; }
    if (A.hover == SEEK) { t = chapterAt(std::clamp((A.mouse.x - SEEK_X) / (w - 2 * SEEK_X), 0.f, 1.f)); if (concealed() || t.empty()) return; } if (t.empty()) return;
    for (auto& q : A.hits) if (q.id == A.hover) { float y = q.r.bottom + 6, k = motion::to(TIP_, 1, .26f, .1f); bool above = y + 30 > h - 4 || A.hover == SEEK; if (above) y = q.r.top - 34; bubble(t, A.hover == SEEK ? A.mouse.x : mid(q.r).x, y, w, k, above ? 6.f : -6.f); return; }
}
static void drawToast(float w, float bottom) {
    static std::wstring t; bool on = GetTickCount64() < A.toastEnd; if (on && t != A.toast) { t = A.toast; } float k = motion::to(HUD_, on ? 1.f : 0.f, .36f, .18f); if (k > .01f && !t.empty()) bubble(t, w / 2, bottom - 36, w, k, 16);
}
static std::wstring clock(double s) { wchar_t b[24]; int t = (int)s; if (t >= 3600) swprintf(b, 24, L"%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60); else swprintf(b, 24, L"%02d:%02d", t / 60, t % 60); return b; }
static void drawWriteBar(float w); static void drawEditor(float w, float top, float bottom); static std::wstring writeStatus(); static std::wstring writeCount();

static void drawLights() {      // close, hide and small, where a Mac has them; the signs show when the pointer is near
    const struct { Id id; Rgb c; } all[] = {{CLOSE, {1, .373f, .341f, 1}}, {HIDE, {.996f, .737f, .18f, 1}}, {ZOOM, {.157f, .784f, .251f, 1}}}; const float cy = A.stage ? 30.f : barMid(), left = A.stage ? 41 - STAGE : 25; float near_ = motion::to(LIGHTS, A.hover == CLOSE || A.hover == HIDE || A.hover == ZOOM ? 1.f : 0.f, .2f);
    for (int i = 0; i < 3; i++) {
        auto& q = all[i]; auto c = D2D1::Point2F(left + i * 23.f, cy); A.hits.push_back({q.id, D2D1::RectF(c.x - 11.5f, cy - 15, c.x + 11.5f, cy + 15)}); float r = 6.6f + .7f * heat(q.id); Place p(scaled(1 - .12f * pressed(q.id), c));
        dc->FillEllipse(D2D1::Ellipse(c, r, r), ink(q.c)); dc->DrawEllipse(D2D1::Ellipse(c, r, r), ink(0, 0, 0, A.stage ? .30f : .16f), .8f); if (near_ < .02f) continue; auto b = ink(.12f, .05f, .02f, .78f * near_); const float k = 2.7f; auto line = [&](float x0, float y0, float x1, float y1) { dc->DrawLine(D2D1::Point2F(c.x + x0, cy + y0), D2D1::Point2F(c.x + x1, cy + y1), b, 1.5f, roundLine.Get()); };
        if (i == 0) { line(-k, -k, k, k); line(-k, k, k, -k); } else { line(-k - .4f, 0, k + .4f, 0); if (i == 2) line(0, -k - .4f, 0, k + .4f); }
    }
}
static void drawQuick(float cy) {      // what one wants to change in the middle of a talk, one press each. The script goes on meanwhile
    float x = A.stage ? 20.f : 92.f; auto ground_ = [&](float wide) { auto r = D2D1::RectF(x, cy - 17, x + wide, cy + 17); dc->FillRoundedRectangle(round(r, 17), ink(.085f, .085f, .115f, .72f)); dc->DrawRoundedRectangle(round(r, 17), fg(.14f), 1); };
    auto group = [&](Id less, Id more, const wchar_t* a, const wchar_t* b, float sa, float sb, const std::wstring& t, float mid_) {
        ground_(68 + mid_); fIcon->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); for (int i = 0; i < 2; i++) { Id id = i ? more : less; auto r = D2D1::RectF(x + (i ? 34 + mid_ : 0), cy - 17, x + (i ? 68 + mid_ : 34), cy + 17); A.hits.push_back({id, r}); Place p(scaled((i ? sb : sa) * (1 - .10f * pressed(id)), mid(r))); hot(r, 17, id); label(i ? b : a, fUiBold.Get(), D2D1::RectF(r.left, cy - 14, r.right, cy + 14), fg(.96f)); }
        fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); label(t, fSmall.Get(), D2D1::RectF(x + 32, cy - 10, x + 36 + mid_, cy + 12), fg(.92f)); fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); x += 68 + mid_ + 8;
    };
    group(SMALLER, BIGGER, L"A", L"A", .82f, 1.22f, L"Text " + std::to_wstring((int)A.size), 44);
    if (!A.voice) group(SLOWER, FASTER, L"\u2212", L"+", 1.2f, 1.2f, std::to_wstring((int)std::lround(A.wpm)) + L" wpm", 52);
    if (W() >= 780) group(CLEARER, DENSER, L"\u2212", L"+", 1.2f, 1.2f, L"Glass " + std::to_wstring((int)std::lround(A.glass * 100)) + L"%", 62);
    const float vw = 128; ground_(vw); auto r = D2D1::RectF(x, cy - 17, x + vw, cy + 17); A.hits.push_back({VOICE, r}); hot(r, 17, VOICE); if (A.voice) dc->FillRoundedRectangle(round(r, 17), ink(T.acc)); label(A.voice ? L"Following voice" : L"Follow my voice", fUiBold.Get(), D2D1::RectF(x, cy - 14, x + vw, cy + 14), A.voice ? ink(.05f, .04f, .02f) : fg(.96f));
}
// Two halves, one of them lit: who can see this window, and the way to change it. A single switch would leave open whether its word
// is the state or what a press does. It says it with a word, a sign, a colour and a place, so that no one of them has to carry it.
static void drawBand(float w, float h, float calm) {
    const bool single = A.locked, big = band() > 50, armed = GetTickCount64() < A.armed, told = GetTickCount64() < A.whyEnd, leak = !A.open && concealed(), sure = listing || A.shield == HIDDEN;
    const float tall = band() - (big ? 14 : 12), wide = std::min(w - 48, single ? 270.f : big ? 480.f : 440.f), x = (w - wide) / 2, y = big ? 9.f : 8.f, half = wide / 2, k = tall / 2; const Rgb green{.055f, .50f, .31f, 1}, amber{1, .72f, .22f, 1}, red{.80f, .14f, .13f, 1}, grey{.36f, .40f, .47f, 1};
    if (A.open) for (int i = 0; i < 2; i++) dc->DrawRoundedRectangle(round(D2D1::RectF(1.5f - X0(), 1.5f, w - 1.5f, h - 1.5f), std::max(0.f, corner() - 1.5f)), ink(amber, i ? 1.f : .30f), i ? 2.f : 5.f);      // the whole window says so
    const float rest = 1 - .85f * calm, at = motion::to(OPEN_, A.open ? 1.f : 0.f, .38f, .10f), other = single ? 0 : armed ? 1 : rest;      // while the script runs, only what is true now stays
    auto all = D2D1::RectF(x, y, x + wide, y + tall); { Fade f(other); if (clear_ > .01f) dc->FillRoundedRectangle(round(all, k), ink(.06f, .06f, .085f, .72f * clear_)); dc->FillRoundedRectangle(round(all, k), fg(.075f)); dc->DrawRoundedRectangle(round(all, k), fg(.10f), 1); }
    const float px = single ? x + 3 : x + 3 + at * (half - 3); auto lit = D2D1::RectF(px, y + 3, px + (single ? wide - 6 : half - 3), y + tall - 3); const Rgb c = A.open ? amber : leak ? red : sure ? green : grey, sign = A.open ? Rgb{.16f, .09f, 0, 1} : Rgb{1, 1, 1, 1};
    for (int i = 3; i > 0; i--) dc->FillRoundedRectangle(round(D2D1::RectF(lit.left - i, lit.top + 1, lit.right + i, lit.bottom + i * 1.6f), k + i - 3), ink(0, 0, 0, .035f));
    dc->FillRoundedRectangle(round(lit, k - 3), ink(c)); dc->DrawRoundedRectangle(round(D2D1::RectF(lit.left + .5f, lit.top + .5f, lit.right - .5f, lit.bottom - .5f), k - 3.5f), ink(1, 1, 1, .22f), 1);
    for (int i = 0; i < 2; i++) {
        const bool on = (i == 1) == A.open; if (single && !on) continue; const Id id = i ? OPENLY : HUSH; auto r = single ? lit : D2D1::RectF(x + i * half, y, x + (i + 1) * half, y + tall); if (!single) A.hits.push_back({id, r});
        Fade f(on ? 1 : other); Place p(scaled(1 - .03f * pressed(id), mid(r))); auto in = D2D1::RectF(r.left + 3, r.top + 3, r.right - 3, r.bottom - 3); if (!on && !single) hot(in, k - 3, id);
        const bool ask = i && armed && !A.open; if (ask) dc->FillRoundedRectangle(round(in, k - 3), ink(amber, .92f)); const Rgb dark{.16f, .09f, 0, 1};
        const std::wstring head = big ? (ask ? L"Press again to show" : i ? L"Normal" : leak ? L"Not hidden" : L"Hidden") : ask ? std::wstring(L"Press again to show") : !on ? (i ? L"Normal" : L"Hidden") : i ? L"Normal: everyone sees it" : told && !leak ? std::wstring(L"Hidden: ") + watch::why(A.sign, true) : leak ? L"Not hidden: script blanked" : sure ? L"Hidden from others" : L"Hidden: checking";
        const std::wstring more = !big ? L"" : ask ? A.whyHid : i ? (!on ? L"Like any other window" : told ? L"Hides itself when a call starts" : L"Everyone can see it") : !on ? L"Only you can see it" : told && !leak ? A.whyHid : leak ? L"The script is blanked" : sure ? L"Only you can see it" : L"Checking";
        const float zoom = big ? 1.14f : 1.f, room = r.right - r.left - 24, sw = big ? 34.f : 28.f, tw = std::min(room - sw, std::max(wideOf(head, fUiBold.Get()) * zoom, more.empty() ? 0.f : wideOf(more, fSmall.Get())) + 3), ix = mid(r).x - (sw + tw) / 2, tx = ix + sw, my = mid(r).y; auto paint = [&] { return on ? ink(sign) : ask ? ink(dark) : fg(.90f); };      // the brush is shared, so it is asked for each time
        { Place q(scaled(big ? 1.25f : 1.f, D2D1::Point2F(ix + 12, my))); label(i ? L"\uE890" : leak ? L"\uE7BA" : L"\uED1A", fIcon.Get(), D2D1::RectF(ix, my - 12, ix + 24, my + 12), paint()); }
        if (big) { { Place q(D2D1::Matrix3x2F::Scale(zoom, zoom, D2D1::Point2F(tx, my - 8))); leading(head, D2D1::RectF(tx, my - 20, tx + tw / zoom + 2, my + 4), paint()); } label(more, fSmall.Get(), D2D1::RectF(tx, my + 1, tx + tw + 4, my + 19), paint()); } else leading(head, D2D1::RectF(tx, my - 12, tx + tw + 4, my + 12), paint());
    }
}
static void drawCorners(float w, float h) { if (IsZoomed(A.h)) return;      // shows that the window can be made larger or smaller from any corner
    const float l = -X0(), near_ = motion::to(GRIPS, A.hover != NONE ? 1.f : 0.f, .4f); if (near_ < .01f) return; const Id ids[4] = {SIZE_LT, SIZE_RT, SIZE_LB, SIZE_RB}; auto all = round(D2D1::RectF(l + 4, 4, w - 4, h - 4), corner() - 4);
    for (int i = 0; i < 4; i++) { const bool right = i & 1, low = i > 1; const float k = heat(ids[i]), z = 26 + 8 * k, cx = right ? w - 4 : l + 4, cy = low ? h - 4 : 4; dc->PushAxisAlignedClip(D2D1::RectF(right ? cx - z : cx - 3, low ? cy - z : cy - 3, right ? cx + 3 : cx + z, low ? cy + 3 : cy + z), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); dc->DrawRoundedRectangle(all, fg((.34f + .60f * k) * near_), 2.2f + 1.4f * k, roundLine.Get()); dc->PopAxisAlignedClip(); }
}
static void drawBar(float w) {
    drawLights(); const float cy = barMid(); if (A.writing) return drawWriteBar(w);
    static const Tab all[] = {{SCRIPT, L"File", 54}, {WRITE, L"Write", 58}, {FONT, L"Text", 54}, {OPACITY, L"Look", 54}, {SPEED, L"Speed", 60}}; int on = A.panel == SCRIPT || A.panel == OPENFILE || A.panel == WAITING || A.panel == LIBRARY ? 0 : A.panel == FONT ? 2 : A.panel == OPACITY ? 3 : A.panel == SPEED || A.panel == RUN ? 4 : -1;
    if (A.playing && !A.panel) drawQuick(cy); else tabs(TABS, all, 5, w / 2 - 147, cy, 34, on);
    float x = w - 16 - 108; auto g = D2D1::RectF(x, cy - 17, x + 108, cy + 17); if (clear_ > .01f) dc->FillRoundedRectangle(round(g, 17), ink(.085f, .085f, .115f, .72f * clear_)); dc->FillRoundedRectangle(round(g, 17), fg(.075f)); dc->DrawRoundedRectangle(round(g, 17), fg(.09f), 1);
    iconButton(SNAP, L"\uE722", x + 3, cy, 34); iconButton(LOCK, L"\uE72E", x + 37, cy, 34); iconButton(SETTINGS, L"\uE713", x + 71, cy, 34, A.panel == SETTINGS || A.panel == KEYS, .90f, 90 * motion::to(GEAR, A.panel == SETTINGS || A.panel == KEYS ? 1.f : 0.f, .55f, .25f));
}
static void drawPanel(Id p, float w, float bottom) {
    for (int row = 0; row < 2; row++) if (Slide sl = sliderAt(row); sl.v) {
        Rise a(row); auto t = track(row); Id id = row ? SLIDER2 : SLIDER; float f = (*sl.v - sl.lo) / (sl.hi - sl.lo), cy = (t.top + t.bottom) / 2; A.hits.push_back({id, D2D1::RectF(t.left - 12, cy - ROW / 2, t.right + 12, cy + ROW / 2)}); f = std::clamp(motion::to(VALUE + p * 2 + row, f, A.press == id ? .09f : .32f, A.press == id ? 0 : .12f), 0.f, 1.f); float kx = t.left + f * (t.right - t.left), big = heat(id) * .5f + std::clamp(pressed(id), 0.f, 1.2f);
        label(sl.name, fUi.Get(), D2D1::RectF(PAD, cy - 14, PAD + 100, cy + 14), fg(.88f)); dc->FillRoundedRectangle(round(t, 2.5f), fg(.17f)); if (kx > t.left + 2) { auto done = D2D1::RectF(t.left, t.top, kx, t.bottom); dc->FillRoundedRectangle(round(done, 2.5f), fill(done)); }
        float r = 8.5f + 1.6f * big; auto c = D2D1::Point2F(kx, cy); if (big > .02f) dc->FillEllipse(D2D1::Ellipse(c, 22, 22), glow(glowBr.Get(), c, 22, 22, .42f * std::min(big, 1.f))); dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy + 1.3f), r + .6f, r + .6f), ink(0, 0, 0, .24f)); dc->FillEllipse(D2D1::Ellipse(c, r, r), ink(1, 1, 1));
        wchar_t b[32]; int v = (int)std::lround(*sl.v); if (sl.v == &A.size) swprintf(b, 32, L"%d", v); else if (sl.v == &A.alpha || sl.v == &A.glass) swprintf(b, 32, L"%d%%", (int)std::lround(*sl.v * 100)); else if (sl.v == &A.margin) swprintf(b, 32, L"%d%%", v); else if (sl.v == &A.wpm) swprintf(b, 32, L"%d wpm", v); else if (v) swprintf(b, 32, L"%d min", v); else swprintf(b, 32, L"Not set");
        label(b, fUi.Get(), D2D1::RectF(t.right + 20, cy - 14, w - 14, cy + 14), fg(.96f));
    }
    auto name = [&](const wchar_t* t, float x, float cy, float wide) { label(t, fUi.Get(), D2D1::RectF(x, cy - 14, x + wide, cy + 14), fg(.88f)); };
    if (p == FONT) { Rise a(2); static const Tab all[] = {{LEFT_, L"Left", 66}, {CENTER_, L"Centre", 74}, {RIGHT_, L"Right", 66}}; name(L"Alignment", PAD, rowY(2), 100); tabs(ALIGNS, all, 3, PAD + 98, rowY(2), 30, A.align); }
    if (p == OPACITY) {
        Rise a(2); float cy = rowY(2), x = PAD; name(L"Text", x, cy, 34); x += 34; for (int i = 0; i < 5; i++) x = swatch(INK0 + i, inkOf(i), x, cy, A.inkId == i);
        x += 14; name(L"Theme", x, cy, 48); x += 46; for (int i = 0; i < 5; i++) x = swatch(i < 4 ? PAPER0 + i : PAPER4, THEMES[i].dot, x, cy, A.paperId == i); x += 14; x = toggle(MIRROR, L"Mirror", x, cy, 88, A.mirror); toggle(FLIP, L"Flip", x, cy, 70, A.flip);
    }
    if (p == SPEED) { Rise a(2); float x = toggle(VOICE, L"Follow my voice", PAD, rowY(2), 146, A.voice); x = toggle(CDOWN, L"Countdown", x + 8, rowY(2), 116, A.countdown); if (rehearsal::last.no) pill(RUN, L"Last run", x + 8, rowY(2), 84); }
    if (p == SETTINGS) {
        const float x0 = PAD + 104; static const Tab all[] = {{MODE0, L"Over my slides", 122}, {MODE2, L"Small", 66}, {(Id)(MODE0 + 1), L"Normal", 74}};
        { Rise a(0); name(L"Window", PAD, rowY(0), 100); tabs(MODES, all, 3, x0, rowY(0), 30, A.mode == compat::MODE_OVERLAY_HUD ? 0 : A.mode == compat::MODE_COMPACT_BAR ? 1 : 2); }
        { Rise a(1); name(L"Behaviour", PAD, rowY(1), 100); float x = toggle(TOPMOST, L"Always on top", x0, rowY(1), 132, A.alwaysOnTop); x = toggle(HOTKEYS, L"Shortcuts", x, rowY(1), 108, A.globalHotkeys); toggle(FOCUSPAUSE, L"Pause when I switch windows", x, rowY(1), 222, A.pauseOnFocusLoss); }
        { Rise a(2); name(L"Problem report", PAD, rowY(2), 100); float x = toggle(DIAGLOG, L"Keep a log", x0, rowY(2), 114, A.log.isEnabled()); x = pill(DIAGEXP, L"Save report", x, rowY(2), 104); pill(DIAGCLEAR, L"Delete", x, rowY(2), 72); }
        { Rise a(3); name(A.globalHotkeys ? L"Ctrl+Alt and" : L"Shortcuts", PAD, rowY(3), 100); float x = x0, cy = rowY(3); if (!A.globalHotkeys) label(L"Off. While locked or hidden, Ctrl+Alt+L or H still brings it back", fUi.Get(), D2D1::RectF(x, cy - 14, w - PAD - 116, cy + 14), fg(.95f));
          else for (auto& k : {std::pair{L"Space", L"play"}, {L"\x2193", L"next"}, {L"L", L"lock"}, {L"H", L"hide"}, {L"W", L"write"}}) { const float tw = wideOf(k.second, fSmall.Get()); x = keyCap(k.first, x, cy, 1); label(k.second, fSmall.Get(), D2D1::RectF(x + 5, cy - 10, x + 9 + tw, cy + 10), fg(.86f)); x += tw + 17; }
          pill(KEYS, L"All shortcuts", w - PAD + 4 - 112, cy, 112); }
    }
    if (p == SCRIPT) drawChoices(w); if (p == WAITING) drawWaiting(w);
}
static void playSign(D2D1_POINT_2F c, float s, float m, ID2D1Brush* b) {      // a triangle in two halves, which open into the two bars of pause
    auto at = [&](float px, float py, float qx, float qy) { return D2D1::Point2F(c.x + s * mix(px, qx, m), c.y + s * mix(py, qy, m)); };
    shape({at(-.52f, -.86f, -.70f, -.80f), at(.16f, -.44f, -.30f, -.80f), at(.16f, .44f, -.30f, .80f), at(-.52f, .86f, -.70f, .80f)}, b, s * .20f); shape({at(.14f, -.45f, .30f, -.80f), at(.84f, -.02f, .70f, -.80f), at(.84f, .02f, .70f, .80f), at(.14f, .45f, .30f, .80f)}, b, s * .20f);
}
static void skipSign(D2D1_POINT_2F c, int dir, ID2D1Brush* b) { float d = (float)dir; shape({D2D1::Point2F(c.x - 4.6f * d, c.y - 5), D2D1::Point2F(c.x + 3 * d, c.y), D2D1::Point2F(c.x - 4.6f * d, c.y + 5)}, b, 1.8f); dc->FillRoundedRectangle(round(D2D1::RectF(c.x + 5.4f * d - 1.1f, c.y - 6, c.x + 5.4f * d + 1.1f, c.y + 6), 1.1f), b); }
static void drawSeek(float w, float y, float strength) {      // how far the script is, in pieces: one for each section. Press or drag to go there
    float x0 = SEEK_X, x1 = w - SEEK_X, done = std::clamp(A.scroll / A.layoutH, 0.f, 1.f), big = motion::to(SEEKING, A.hover == SEEK || A.press == SEEK ? 1.f : 0.f, .26f, .2f), t = 1.6f + 1.3f * big, at = x0 + done * (x1 - x0); A.hits.push_back({SEEK, D2D1::RectF(x0 - 8, y - 7, x1 + 8, y + 8)}); readChapters();
    auto piece = [&](float a, float b, bool lit) { if (b - a < .5f) return; auto r = D2D1::RectF(a, y - t, b, y + t); dc->FillRoundedRectangle(round(r, std::min(t, (b - a) / 2)), lit ? fill(D2D1::RectF(x0, y - t, x1, y + t), strength) : fg(.16f * strength)); };
    std::vector<float> cut{0}; if (!concealed()) for (auto& c : chapters) if (&c != &chapters[0] && (c.first - cut.back()) * (x1 - x0) > 14) cut.push_back(c.first); cut.push_back(1);
    for (size_t i = 0; i + 1 < cut.size(); i++) { float a = x0 + cut[i] * (x1 - x0) + (i ? 1.5f : 0), b = x0 + cut[i + 1] * (x1 - x0) - (i + 2 < cut.size() ? 1.5f : 0); piece(a, b, false); piece(a, std::min(b, at), true); }
    if (big > .02f) { float r = 6.5f * std::min(big, 1.15f); auto c = D2D1::Point2F(at, y); dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(at, y + 1), r + .5f, r + .5f), ink(0, 0, 0, .25f)); dc->FillEllipse(D2D1::Ellipse(c, r, r), ink(1, 1, 1)); }
}
static void drawMic(float x, float cy, const Says& heard, bool press, bool roomy) {      // the microphone, or what it hears
    if (roomy || !press) { auto r = D2D1::RectF(x, cy - 13, x + 92, cy + 13); if (press) { A.hits.push_back({MIC, r}); hot(r, 13, MIC, A.panel == MIC ? .16f : 0); } bool out = micOn() && heard.v >= BLOCKED && heard.v <= DEAD; if (!micOn() && !press) return; label(out ? L"\uEC54" : L"\uE720", fIcon.Get(), D2D1::RectF(x + 2, r.top, x + 24, r.bottom), micOn() ? ink(micTint(heard.v)) : fg(.86f)); if (micOn()) wave(x + 27, cy, 15, 2, 2, 17, micTint(heard.v)); else label(L"Check mic", fUi.Get(), D2D1::RectF(x + 26, r.top, r.right, r.bottom), fg(.86f)); return; }
    auto r = D2D1::RectF(x, cy - 17, x + 34, cy + 17); A.hits.push_back({MIC, r}); Place p(scaled(1 - .10f * pressed(MIC), mid(r))); hot(r, 17, MIC, A.panel == MIC ? .16f : 0); bool ok = micOn() && !(heard.v >= BLOCKED && heard.v <= DEAD); if (ok) wave(x + 6.5f, cy, 6, 2.4f, 1.4f, 20, heard.other && !wrong(heard.v) ? warn() : micTint(heard.v)); else label(micOn() ? L"\uEC54" : L"\uE720", fIcon.Get(), r, micOn() ? ink(bad()) : fg(.90f));
}
// The status dot changes twice a second, also while nothing else does. Then only the dot is drawn, into a buffer that already holds the same picture.
// There are BUFFERS of them in turn, so that is so after BUFFERS - 1 whole frames of an unchanged window. Every tenth time it is all drawn anyway.
static void draw(bool dotOnly = false) {
    static int same = 0; same = dotOnly && same < 10 ? same + 1 : 0; bool part = same >= (int)BUFFERS;
    if (!chain || !dc) return;      // the device is lost and not back yet
    if (IsIconic(A.h)) { Sleep(15); return; }      // nothing to see, and no screen to wait for
    LARGE_INTEGER tf0, tf1; QueryPerformanceCounter(&tf0); { static LARGE_INTEGER last{}; double ms = last.QuadPart ? qpcMs(last, tf0) : 100; last = tf0; motion::begin(ms > 60 ? .016f : (float)(ms / 1000)); }      // after a rest the first step is a normal one
    ComPtr<IDXGISurface> s; if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&s)))) return; ComPtr<ID2D1Bitmap1> bm; auto bp = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), (float)A.dpi, (float)A.dpi);
    if (FAILED(dc->CreateBitmapFromDxgiSurface(s.Get(), &bp, &bm))) return; dc->SetTarget(bm.Get()); dc->SetDpi((float)A.dpi, (float)A.dpi); dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); dc->BeginDraw(); A.hits.clear(); if (A.hits.capacity() < 64) A.hits.reserve(64);
    clear_ = motion::to(CLEAR_, glassy() ? 1.f : 0.f, .7f); clear_ = std::clamp(clear_, 0.f, 1.f); blendTheme(); ga = 1; const float x0 = X0(); if (A.stage != (x0 > 0)) { A.stage = x0 > 0; buildLayout(); layoutText(); part = false; same = 0; } stageColours(); lookBrushes(); world = D2D1::Matrix3x2F::Translation(x0, 0); dc->SetTransform(world); if (!roundLine) d2f->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &roundLine);
    float w = W(), h = H(); static bool fresh = true; if (A.hidden || fresh) { fresh = false; motion::set(APPEAR, 0); } float there = A.hidden ? 0 : std::clamp(motion::to(APPEAR, 1, .42f), 0.f, 1.f);
    { static ULONGLONG asked; if (ULONGLONG now = GetTickCount64(); !asked || now - asked > 2000) { asked = now; const bool was = frost; frost = glass::allowed(A.dxgiSoftwareAdapter) && SUCCEEDED(glass::error) && glass::error != S_FALSE; if (frost != was) { part = false; same = 0; } } glass::fit((w + x0) * A.dpi / 96, h * A.dpi / 96, corner() * A.dpi / 96, frost ? there * (1 - .80f * clear_) : 0); }
    if (part) dc->PushAxisAlignedClip(D2D1::RectF(A.dot.x - 10, A.dot.y - 10, A.dot.x + 10, A.dot.y + 10), D2D1_ANTIALIAS_MODE_ALIASED); dc->Clear(D2D1::ColorF(0, 0, 0, 0));
    if (!A.hidden) {
        const bool chrome = !A.locked; const float foot = footNow(), bottom = h - foot, home = chrome ? barEnd() : band() + 4; Fade whole(there); Place grow(scaled(.965f + .035f * there, D2D1::Point2F(w / 2, h / 2)));
        sheet(w + x0, h, bm.Get()); if (A.stage && clear_ < .99f) { Fade f(1 - clear_); drawStageLight(h, bottom); drawStage(h); } if (concealed() && (A.panel == SCRIPT || A.panel == OPENFILE || A.panel == LIBRARY || A.panel == RUN)) { A.panel = NONE; shownPanel = NONE; }      // no file names either
        if (clear_ > .01f) {      // the glass is a little darker behind the words, with a soft edge; beside them it is clear
            if (!shade) { D2D1_GRADIENT_STOP q[2] = {{0, {.02f, .02f, .03f, 0}}, {1, {.02f, .02f, .03f, 1}}}; ComPtr<ID2D1GradientStopCollection> c; dc->CreateGradientStopCollection(q, 2, &c); if (c) dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(1, 0)), c.Get(), &shade); }
            if (shade) { shade->SetStartPoint(D2D1::Point2F(A.stage ? -70.f : -1.f, 0)); shade->SetEndPoint(D2D1::Point2F(A.stage ? 24.f : 0.f, 0)); shade->SetOpacity(ga * .30f * clear_); dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), sheetShape(w, h)), nullptr); dc->FillRectangle(D2D1::RectF(-X0(), 0, w, h), shade.Get()); dc->PopLayer(); }
        }
        if (A.panel && A.panel != shownPanel) { openedAt = GetTickCount64(); motion::set(CONTENT, 0); } if (A.panel) shownPanel = A.panel;
        float calm = motion::to(CALM, A.playing && A.hover == NONE && !A.panel && !A.writing && A.count <= 0 ? 1.f : 0.f, .7f), quiet = 1 - mix(.70f, 1.f, clear_) * calm;      // while the script runs and the pointer is elsewhere, the buttons step back

        // the panel, first where it will end up
        const bool open = A.panel != NONE; float top = home;
        if (open && (A.panel == MIC || A.panel == OPENFILE)) { int n = A.panel == MIC ? [] { std::lock_guard<std::mutex> l(micLock); return (int)mics.all.size() + 1; }() : (int)docs.size(); float head = A.panel == MIC ? panelTop() + MIC_HEAD : panelTop() + 32; top = n ? head + MIC_ROW * std::clamp((int)((bottom - head - 10) / MIC_ROW), 1, n) + 10 : head + 8; } else if (open && A.panel == LIBRARY) top = libraryEnd(bottom); else if (open && A.panel == RUN) top = runEnd(bottom); else if (open) top = panelEnd();
        float edge = chrome ? motion::to(TOP_, top, .40f, .10f) : (motion::set(TOP_, home), home); if (A.writing) { motion::set(TOP_, home); edge = home; }
        float textTop = open || edge > home + .5f ? std::max(home, edge) : home;
        if (concealed()) {
            std::wstring n = A.mirrored ? L"Your screen is being duplicated, so others would see your script. Press Windows+P and choose Extend to read it here."
                : A.remote ? L"Somebody is connected to this PC from elsewhere and could see your script. Sit at the PC itself to read it here."
                : !A.osSupported ? L"This Windows is too old to hide the window from screen sharing. Update Windows, or press Normal to read it where others can see it."
                : !A.dwmComposing ? L"Windows cannot hide this window right now, so your script is not shown. Restart the PC, or press Normal to read it where others can see it."
                : !A.flagOk ? L"Windows did not confirm that this window is hidden, so your script is not shown. Restart the app, or press Normal to read it where others can see it."
                : L"Screen sharing can see this window, so your script is not shown.";
            float my = (textTop + bottom) / 2; label(n, fNotice.Get(), D2D1::RectF(PAD + 10, my - 38, w - PAD - 10, my + 38), fg(1));
        } else if (A.writing) drawEditor(w, home, bottom);
        else if (script && bottom - textTop > 40) {
            const float t = textTop; float lh = A.size * 1.42f, ry = t + 12 + std::clamp((bottom - t) - 12 - 4.6f * lh, 0.f, (bottom - t) * (A.stage && !A.panel ? .24f : .10f));      // some lines above to pick up from again, but first of all four lines ahead: the eyes are well in front of the voice
            dc->PushAxisAlignedClip(D2D1::RectF(0, t + 1, w, bottom), D2D1_ANTIALIAS_MODE_ALIASED); const Rgb tc = inkOf(A.inkId); float dim = A.inkId || T.light > .5f ? .96f : .78f;
            A.area = D2D1::RectF(0, t, w, bottom); A.textX = PAD + w * A.margin / 100; A.textY = ry; dc->SetTransform(D2D1::Matrix3x2F(A.mirror ? -1.f : 1.f, 0, 0, A.flip ? -1.f : 1.f, A.mirror ? w : 0, A.flip ? t + bottom : 0) * world);
            if (!scriptGrad || !amberGrad || gradInkId != A.inkId * 100000 + themeVersion + accVersion || gradSize != A.size || gradTop != t || gradBot != bottom) {
                float fade = 1 - std::min(.3f, A.size * .9f / (bottom - t));
                const float read = A.stage ? .60f : .22f;      // a large window keeps the lines that were just read in view, to pick up again from
                D2D1_GRADIENT_STOP st[7] = {{0, {1, 1, 1, .0f}}, {std::max(.005f, (ry - t) * .45f / (bottom - t)), {1, 1, 1, dim * read}}, {std::max(.01f, (ry - t - 2) / (bottom - t)), {1, 1, 1, dim * .85f}}, {std::min(.98f, (ry - t + 2) / (bottom - t)), {1, 1, 1, 1}}, {std::min(fade - .01f, (ry - t + 2 * lh) / (bottom - t)), {1, 1, 1, 1}}, {fade, {1, 1, 1, dim}}, {1, {1, 1, 1, .0f}}};
                for (auto& q : st) { q.color.r = tc.r; q.color.g = tc.g; q.color.b = tc.b; }
                ComPtr<ID2D1GradientStopCollection> sc; dc->CreateGradientStopCollection(st, 7, &sc);
                scriptGrad.Reset(); for (ComPtr<ID2D1LinearGradientBrush>* g : std::initializer_list<ComPtr<ID2D1LinearGradientBrush>*>{std::addressof(scriptGrad), std::addressof(saidGrad), std::addressof(freshGrad)}) { g->Reset(); dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, t), D2D1::Point2F(0, bottom)), sc.Get(), g->GetAddressOf()); }
                for (auto& q : st) { q.color = {T.acc.r, T.acc.g, T.acc.b, q.color.a > .5f ? 1.f : q.color.a}; }
                ComPtr<ID2D1GradientStopCollection> ac; dc->CreateGradientStopCollection(st, 7, &ac);
                amberGrad.Reset(); dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, t), D2D1::Point2F(0, bottom)), ac.Get(), &amberGrad);
                gradInkId = A.inkId * 100000 + themeVersion + accVersion; gradSize = A.size; gradTop = t; gradBot = bottom; gradScriptDirty = true;
            }
            if (clear_ > .01f) makeHalo(A.scroll - (ry - t), bottom - t, w - A.textX, bm.Get());
            { static bool marked; const bool mark = A.playing && byWords(); if (mark != marked) { marked = mark; gradScriptDirty = true; } }
            if (gradScriptDirty && amberGrad) { script->SetDrawingEffect(nullptr, DWRITE_TEXT_RANGE{0, (UINT32)A.text.size()}); colourSaid(); for (auto& r : A.ranges) script->SetDrawingEffect(amberGrad.Get(), DWRITE_TEXT_RANGE{r.pos, r.len}); gradScriptDirty = false; }
            { static float ly = 0, lt = 0; bool over = A.hover == BODY && !A.playing && A.press == NONE; if (over) { BOOL in, tr; DWRITE_HIT_TEST_METRICS q; float my = A.flip ? t + bottom - A.mouse.y : A.mouse.y; if (SUCCEEDED(script->HitTestPoint(0, my - ry + A.scroll, &tr, &in, &q)) && q.height > 0) { ly = q.top; lt = q.height; } }
              float k = motion::to(LINE_, over ? 1.f : 0.f, .22f); if (k > .01f && lt > 0) dc->FillRoundedRectangle(round(D2D1::RectF(20, ry - A.scroll + ly, w - 18, ry - A.scroll + ly + lt), 12), fg(.055f * k)); }      // the line that a click would go on from
            if (scriptGrad && amberGrad) { const float show = A.count > 0 ? .35f : 1.f; scriptGrad->SetOpacity(ga * show); amberGrad->SetOpacity(ga * show); auto m = D2D1::RectF(13, ry + 5, 16.5f, ry + lh - 5); dc->FillRoundedRectangle(round(m, 1.75f), fill(m)); if (clear_ > .01f && halo.soft) { dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), clear_, scriptGrad.Get()), nullptr); const float hy = ry - A.scroll + halo.top; auto hr = D2D1::RectF(A.textX - 24, hy, A.textX - 24 + halo.soft->GetSize().width, hy + halo.tall); dc->DrawBitmap(halo.soft.Get(), &hr, 1, D2D1_INTERPOLATION_MODE_LINEAR); dc->PopLayer(); } if (A.playing && byWords() && A.count <= 0) { V.freshFor += motion::dt; if (freshGrad) freshGrad->SetOpacity(mix(1, .56f, std::clamp(V.freshFor / .35f, 0.f, 1.f)) * ga * show); if (saidGrad) saidGrad->SetOpacity(.56f * ga * show); drawPlace(ry - A.scroll); } dc->DrawTextLayout(D2D1::Point2F(A.textX, ry - A.scroll), script.Get(), scriptGrad.Get()); } dc->SetTransform(world); dc->PopAxisAlignedClip();
            if (A.count > 0) {      // the last second of each number runs around it
                auto c = D2D1::Point2F(w / 2, (t + bottom) / 2); float n = std::ceil(A.count), part = 1 - (n - A.count), pop = std::max(0.f, part - .72f) / .28f; dc->FillEllipse(D2D1::Ellipse(c, 84, 84), glow(glowBr.Get(), c, 84, 84, .40f)); auto disc = D2D1::RectF(c.x - 36, c.y - 36, c.x + 36, c.y + 36); dc->FillEllipse(D2D1::Ellipse(c, 36, 36), ink(T.low, .92f)); dc->DrawEllipse(D2D1::Ellipse(c, 34, 34), fg(.16f), 4); arc(c, 34, part, fill(disc), 4);
                Place p(scaled(1 + .35f * pop * pop, c)); Fade f(1 - pop * .75f); label(std::to_wstring((int)n), fBig.Get(), D2D1::RectF(c.x - 30, c.y - 31, c.x + 30, c.y + 29), fg(1));
            }
        }
        if (chrome && edge > home + 1) {      // the panel grows out of the bar, and what is in it follows
            auto r = D2D1::RectF(10, panelTop() - 4, w - 10, std::max(panelTop() - 2, edge - 4)); float k = motion::to(CONTENT, open ? 1.f : 0.f, open ? .30f : .16f), body = std::clamp((edge - home) / 40, 0.f, 1.f); { Fade f(body); if (clear_ > .01f) dc->FillRoundedRectangle(round(r, 22), ink(.045f, .045f, .062f, .84f * clear_)); dc->FillRoundedRectangle(round(r, 22), ground(.055f)); }
            size_t before = A.hits.size(); Id real = A.panel; A.panel = shownPanel;
            if (shownPanel && k > .01f && !(concealed() && !open)) { Fade f(k); dc->PushAxisAlignedClip(r, D2D1_ANTIALIAS_MODE_ALIASED); if (shownPanel == MIC) { if (micOn()) drawMicPanel(w, bottom); } else if (shownPanel == OPENFILE) drawDocs(w, bottom); else if (shownPanel == LIBRARY) drawLibrary(w, bottom); else if (shownPanel == RUN) drawRun(w, bottom); else if (shownPanel == KEYS) drawKeys(w); else drawPanel(shownPanel, w, bottom); dc->PopAxisAlignedClip(); }
            A.panel = real; if (!open) { A.hits.resize(before); if (k <= .01f) shownPanel = NONE; }
        }
        if (!A.writing) A.hits.push_back({BODY, D2D1::RectF(8, open ? top : home, w - 8, bottom - 4)});
        if (chrome) { Fade f(quiet); drawBar(w); drawCorners(w, h); }
        drawBand(w, h, calm);

        // the player: what the window is doing on the left, the controls in the middle, the time on the right
        const bool player = chrome && !A.writing; const float cy = !player ? h - foot / 2 : A.stage ? h - 42 : h - 27; A.dot = D2D1::Point2F(28, std::round(cy)); Says heard{QUIET, L"", L"", false}; if (micOn()) heard = micSays(); bool alarm = micOn() && (wrong(heard.v) || heard.other);
        std::wstring left; if (A.hover == BODY && !hintFor(BODY).empty()) left = hintFor(BODY); else if (alarm) left = heard.other && !wrong(heard.v) ? heard.more : heard.head; else if (A.locked) left = L"Locked. Clicks pass through. Ctrl+Alt+L unlocks";
        else if (A.playing && A.holding) left = L"Waiting for the next slide"; else if (A.playing && A.voice && waking) left = L"Getting ready to listen"; else if (A.playing && A.voice && !speaking && !byWords()) left = L"Waiting for your voice"; else if (A.playing && A.voice && !byWords()) left = L"Moving while you speak"; else if (A.playing && A.voice && V.f.hits && V.quiet > 1) left = L"Paused with you"; else if (A.playing && A.voice) left = !V.f.hits ? (V.since > 6 ? L"No match yet. Read a line you can see" : L"Read any line you can see") : offScript() ? L"Off script. I'll wait here" : L"Following you";
        else if (A.writing) left = writeStatus();
        else if (A.playing && A.byPoint && A.length < 1 && A.globalHotkeys) left = L"Ctrl+Alt+Down: next point"; else if (A.slides && !A.slide && D.doc.empty()) left = D.want.empty() ? L"Open your deck in PowerPoint" : L"Waiting for PowerPoint"; else if (A.playing && A.slides && D.doc.empty()) left = L"Following your slides";
        else left = A.open ? L"Others can see this" : showInCaptures && !listing ? L"Test build: can be captured" : listing || A.shield == HIDDEN ? L"Checked: not in captures" : A.shield == VISIBLE ? L"Screen sharing can see this" : L"Checking screen sharing";
        if (A.log.isEnabled() && left == L"Checked: not in captures") left += w > 860 ? L"    Log on" : L"";      // the answer in words, not by colour alone
        if (clear_ > .01f) { const float lw = std::min(wideOf(left, fUi.Get()) + 40, player ? w / 2 - 122 - 12 : w - 330 - 12); dc->FillRoundedRectangle(round(D2D1::RectF(12, cy - 16, 12 + lw, cy + 16), 16), ink(.03f, .03f, .042f, .66f * clear_)); if (player) dc->FillRoundedRectangle(round(D2D1::RectF(w - 152, cy - 26, w - 14, cy + 26), 20), ink(.03f, .03f, .042f, .66f * clear_)); }      // what stays is readable over anything
        const float cx = w / 2; label(left, fUi.Get(), D2D1::RectF(41, cy - 14, player ? cx - 122 : w - 330, cy + 14), alarm && (left == heard.head || left == heard.more) ? ink(warn()) : A.shield == VISIBLE && !shown() ? ink(bad()) : fg(.86f));
        const float done = std::clamp(A.scroll / A.layoutH, 0.f, 1.f); double leftS = talkSeconds() * (1 - done), behind = A.elapsed - done * A.length * 60; wchar_t lb[48];
        if (A.writing) swprintf(lb, 48, L"%ls", writeCount().c_str()); else if (A.byPoint && A.length < 1) { if (int k = pointNow()) swprintf(lb, 48, L"Point %d of %d", k, A.points); else swprintf(lb, 48, L"%d point%ls", A.points, A.points == 1 ? L"" : L"s"); } else if (A.length >= 1 && A.started && std::fabs(behind) >= 5) swprintf(lb, 48, L"%ls %ls", clock(std::fabs(behind)).c_str(), behind > 0 ? L"behind" : L"ahead"); else swprintf(lb, 48, L"%ls left", clock(leftS).c_str());
        if (!player) { trailing(lb, D2D1::RectF(w - 200, cy - 14, w - 26, cy + 14), fg(.86f)); drawMic(w - 316, cy, heard, chrome, true); dc->DrawLine(D2D1::Point2F(24, bottom), D2D1::Point2F(w - 24, bottom), fg(.09f), 1); }
        else {
            drawSeek(w, bottom + 4, mix(1, .75f, calm)); const size_t cut = std::wstring(lb).rfind(L" left"); const bool big = A.stage && cut != std::wstring::npos;
            if (big) { label(std::wstring(lb).substr(0, cut), fClock.Get(), D2D1::RectF(cx + 130, cy - 24, w - 26, cy + 6), fg(1)); trailing(A.started ? L"left, " + clock(A.elapsed) + L" so far" : L"left", D2D1::RectF(cx + 130, cy + 4, w - 26, cy + 24), fg(.80f)); }
            else { float tw = wideOf(lb, fUi.Get()); trailing(lb, D2D1::RectF(cx + 170, cy - 14, w - 26, cy + 14), fg(.86f)); label(clock(A.elapsed), fTimer.Get(), D2D1::RectF(w - 26 - tw - 78, cy - 14, w - 26 - tw - 10, cy + 14), A.length >= 1 && A.elapsed > A.length * 60 ? ink(bad()) : fg(A.started ? 1.f : .80f)); }
            Fade f(quiet); { const float up = A.stage ? 27.f : 22.f; auto r = D2D1::RectF(cx - 114, cy - up, cx + 114, cy + up); for (int i = 4; i > 0; i--) dc->FillRoundedRectangle(round(D2D1::RectF(r.left - i * 1.6f, r.top + 2, r.right + i * 1.6f, r.bottom + 1.5f + i * 2.f), up + i), ink(0, 0, 0, .028f)); dc->FillRoundedRectangle(round(r, up * .86f), ink(tone({.175f, .175f, .205f, 1}, {1, 1, 1, 1}))); }      // the controls float above the paper
            iconButton(RESET, L"\uE72C", cx - 103, cy, 34, false, .90f, 360 * motion::to(SPIN, 1, .7f, .12f));
            for (int d : {-1, 1}) { Id id = d < 0 ? PREV : NEXT; auto r = D2D1::RectF(cx + d * 45 - 17, cy - 17, cx + d * 45 + 17, cy + 17); A.hits.push_back({id, r}); Place p(scaled(1 - .10f * pressed(id), mid(r))); hot(r, 17, id); skipSign(D2D1::Point2F(mid(r).x + 3 * d * std::max(0.f, pressed(id)), cy), d, fg(.92f)); }
            const float big2 = A.stage ? 22.f : 18.f; auto r = D2D1::RectF(cx - big2, cy - big2, cx + big2, cy + big2); A.hits.push_back({PLAY, r}); { Place p(scaled(1 + .05f * heat(PLAY) - .12f * pressed(PLAY), mid(r))); dc->FillRoundedRectangle(round(r, big2 * .74f), keyFill()); playSign(D2D1::Point2F(cx + .5f, cy), 8.2f, motion::to(MORPH, A.playing ? 1.f : 0.f, .30f, .12f), keySign()); }
            drawMic(cx + 69, cy, heard, true, false);
        }
        drawTip(w, h); drawToast(w, bottom);
        ga = there; dc->FillEllipse(D2D1::Ellipse(A.dot, 9, 9), glow(lightBr.Get(), A.dot, 9, 9, .22f)); dc->SetTransform(D2D1::Matrix3x2F::Translation(x0, 0)); br->SetColor(A.open ? D2D1::ColorF(.96f, .62f, .10f) : DOTS[listing ? HIDDEN : A.shield][A.phase]); dc->FillEllipse(D2D1::Ellipse(A.dot, 4.5f, 4.5f), br.Get());      // last, on top and always solid, because the capture check looks for its colour
    }
    ga = 1; if (motion::moving && !A.hidden) A.dirty = true;
    if (part) dc->PopAxisAlignedClip();
    HRESULT hr = dc->EndDraw(); dc->SetTarget(nullptr); if (SUCCEEDED(hr)) hr = chain->Present(1, 0);
#ifdef CAPTURE_CONTROL
    if (testLose == 1) { testLose = 0; hr = DXGI_ERROR_DEVICE_REMOVED; }
    testFrame = hr;
#endif
    QueryPerformanceCounter(&tf1); A.lastFrameRenderMs = qpcMs(tf0, tf1);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || hr == (HRESULT)D2DERR_RECREATE_TARGET) {
        A.log.record("warning", "graphics", "D3D11/D2D target lost; resetting graphics pipeline", 0, hr);
        recoverGraphics();
    }
}

// ---------- input ----------
static int sides(Id id) { return id == SIZE_L ? 1 : id == SIZE_U ? 2 : id == SIZE_R ? 4 : id == SIZE_B ? 8 : id == SIZE_LT ? 3 : id == SIZE_RT ? 6 : id == SIZE_LB ? 9 : id == SIZE_RB ? 12 : 0; }      // which edges move: left 1, top 2, right 4, bottom 8
static Id hitTest(float x, float y) {
    const float w = W(), h = H(), l = -X0(), corner = 26, edge = 8; const bool L = x < l + corner, R = x > w - corner, T_ = y < corner, B = y > h - corner;
    if (L && T_ && (x - l) + y < corner) return SIZE_LT; if (R && T_ && (w - x) + y < corner) return SIZE_RT; if (L && B && (x - l) + (h - y) < corner) return SIZE_LB; if (R && B) return SIZE_RB;
    if (x < l + edge) return SIZE_L; if (x > w - edge) return SIZE_R; if (y < edge) return SIZE_U; if (y > h - edge) return SIZE_B;
    for (auto& t : A.hits) if (x >= t.r.left && x < t.r.right && y >= t.r.top && y < t.r.bottom) return t.id; return DRAG;
}
static void registerKeys(bool typing, int also) {      // while you type, only hide stays: Ctrl+Alt is also AltGr, which types letters on many keyboards
    const UINT m = MOD_CONTROL | MOD_ALT; struct { int id; UINT mod, vk; } k[] = {{1, m | MOD_NOREPEAT, VK_SPACE}, {2, m, VK_UP}, {3, m, VK_DOWN}, {4, m | MOD_NOREPEAT, 'L'}, {5, m | MOD_NOREPEAT, 'H'}, {6, m | MOD_NOREPEAT, 'R'}, {7, m, VK_OEM_PLUS}, {8, m, VK_OEM_MINUS}, {9, m, VK_NEXT}, {10, m, VK_PRIOR}, {11, m | MOD_NOREPEAT, 'C'}, {12, m | MOD_NOREPEAT, 'V'}, {13, m | MOD_NOREPEAT, 'N'}, {14, m | MOD_NOREPEAT, 'W'}, {15, m | MOD_NOREPEAT, 'M'}};
    static bool told; int okCount = 0, bad = 0; DWORD lastErr = 0; std::wstring which; static const wchar_t* names[] = {L"", L"Space", L"Up", L"Down", L"L", L"H", L"R", L"Plus", L"Minus", L"Page Down", L"Page Up", L"C", L"V", L"N", L"W", L"M"};
    for (auto& x : k) {
        bool want = (A.globalHotkeys && (!typing || x.id == 5)) || x.id == also || (x.id == 4 && A.locked) || (x.id == 5 && A.hidden);
        if (want && !have[x.id]) {
            SetLastError(0);
            have[x.id] = RegisterHotKey(A.h, x.id, x.mod, x.vk) != 0;
            if (!have[x.id]) { bad++; lastErr = GetLastError(); which = names[x.id]; }
        }
        if (!want && have[x.id]) { UnregisterHotKey(A.h, x.id); have[x.id] = false; }
        if (have[x.id]) okCount++;
    }
    A.hkOk = okCount; A.hkFail = bad;
    if (lastErr) A.lastHkErr = lastErr;
    if (bad) A.log.record("warning", "hotkeys", "One or more global Ctrl+Alt hotkeys could not be registered; local keys & UI buttons remain active", lastErr);
    if (bad && !told) {
        told = true;
        keyNews = (lastErr == ERROR_ACCESS_DENIED ? L"Windows blocks Ctrl+Alt shortcuts on this PC. Use the buttons"
            : bad == 1 ? L"Another app already uses Ctrl+Alt+" + which : std::to_wstring(bad) + L" shortcuts are used by other apps. The buttons work");
    }
    syncDiagSnapshot();
}

// ---------- writing ----------
// The one time this window takes the keyboard: from Write until Done. Then the keyboard goes back to the window that had it.
struct Step { std::wstring text; UINT32 caret, anchor; int id = 0; std::shared_ptr<std::map<int, std::wstring>> mine; std::wstring script; };      // id: the slide it was written for. script: its place in the library. mine: the notes of all slides, when one step changed many
static struct {
    std::wstring text; UINT32 caret = 0, anchor = 0; float scroll = 0, goal = -1; bool deck = false, edited = false, unsaved = false; std::vector<Step> undo, redo; std::wstring stackOf;
    int kind = 0; UINT32 at = 0; ULONGLONG when = 0, blink = 0, click = 0; int clicks = 0; bool fromTop = true; POINT where{}; Parsed count; ComPtr<IDWriteTextLayout> lay;
    int id = 0, slide = 0, strip = 0, ready = 0, allWords = 0; bool swallow = false; split::Result offer; std::wstring offered; bool own = false, share = false; std::wstring from;      // the slide that is open; offer: a long text and the slides it would go to; own: it is the script of this app; share: that script is there to be offered; from: the place in the library of the script that was open
} E;
static const float WRITE_SIZE = 18, WRITE_LINE = 26;
// With a deck there is one slide at a time: a strip of all slides, the name of the open one, and its notes.
static bool lowDeck() { return H() < 400; }      // no room for pictures of the slides
static float stripTall() { return lowDeck() ? 32.f : 62.f; }
static float headTop() { return barEnd() + 2 + stripTall(); }
static float writeTop() { return E.deck ? headTop() + 38 : barEnd() + 8; }
static float writeView() { return std::max(40.f, H() - FOOT - writeTop() - 4); }
static bool caretOn() { return (GetTickCount64() - E.blink) / 530 % 2 == 0; }
static UINT32 lo() { return std::min(E.caret, E.anchor); }
static UINT32 hi() { return std::max(E.caret, E.anchor); }
static D2D1_POINT_2F spot(UINT32 pos) { FLOAT x = 0, y = 0; DWRITE_HIT_TEST_METRICS m; if (E.lay) E.lay->HitTestTextPosition(pos, FALSE, &x, &y, &m); return D2D1::Point2F(x, y); }
static void scrollText(float d) { DWRITE_TEXT_METRICS m{}; if (E.lay) E.lay->GetMetrics(&m); E.scroll = std::clamp(E.scroll + d, 0.f, std::max(0.f, m.height + WRITE_LINE - writeView())); A.dirty = true; }
static void showCaret() { float y = spot(E.caret).y, v = writeView(); if (y < E.scroll) E.scroll = y; if (y + WRITE_LINE > E.scroll + v) E.scroll = y + WRITE_LINE - v; E.blink = GetTickCount64(); A.dirty = true; }
static size_t lineStart(size_t p);
static size_t lineEnd(size_t p);
static void layoutText() {
    if (!A.writing || !dw) return; E.count = parse(E.text); ComPtr<IDWriteTextFormat> f; dw->CreateTextFormat(uiFont.c_str(), brand.Get(), DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, WRITE_SIZE, L"", &f); f->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, WRITE_LINE, WRITE_LINE * .74f);
    E.lay.Reset(); dw->CreateTextLayout(E.text.c_str(), (UINT32)E.text.size(), f.Get(), std::max(120.f, W() - 2 * PAD), 1e6f, &E.lay);
    if (E.deck) { E.ready = E.allWords = 0; for (auto& c : D.cards) { auto n = c.id == E.id ? E.count.words : parse(pointsOf(c)).words; E.ready += n > 0; E.allWords += n; } }
    paintText(); showCaret();
}
static void paintText() {      // titles, dots and cues are amber here too; the colour belongs to the graphics device, so this runs again when that is replaced
    if (E.lay && amberBr) {
        size_t a = 0;
        while (a <= E.text.size()) {
            size_t e = lineEnd(a); std::wstring l = E.text.substr(a, e - a);
            auto paint = [&](size_t p, size_t n, bool bold) { DWRITE_TEXT_RANGE t{(UINT32)p, (UINT32)n}; E.lay->SetDrawingEffect(amberBr.Get(), t); if (bold) E.lay->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD, t); };
            if (!l.empty() && l[0] == L'#') paint(a, l.size(), true);
            else { size_t d = bulletAt(l); if (d != std::wstring::npos) paint(a + d, 1, true); for (size_t c = l.find(L'['); c != std::wstring::npos;) { size_t q = l.find(L']', c); if (q == std::wstring::npos) break; paint(a + c, q - c + 1, false); c = l.find(L'[', q); } }
            a = e + 1;
        }
    }
}
static size_t lineStart(size_t p) { return p ? E.text.rfind(L'\n', p - 1) + 1 : 0; }      // npos + 1 is 0
static size_t lineEnd(size_t p) { return std::min(E.text.find(L'\n', p), E.text.size()); }
static bool commit() {
    if (!E.unsaved) return true; E.unsaved = false; A.dirty = true;
    if (E.deck) {
        if (int i = slideOf(E.id)) { std::wstring t = tidy(E.text); if (t == D.cards[i - 1].notes) D.mine.erase(E.id); else D.mine[E.id] = t; } saveMine(); return true;
    }
    (A.slides ? A.ownRaw : A.raw) = E.text; (A.slides ? A.ownPath : A.path).clear(); library::keep(E.text, false); return true;
}
static bool backup(const std::wstring& old) { if (old.find_first_not_of(L" \r\n\t") == std::wstring::npos || old == SAMPLE) return false; writeFile(dataDir() + L"\\script-previous.txt", old); return true; }
static void remember(const std::wstring& old) {      // a script that is about to be replaced can be undone in the editor, and stays on disk
    if (!backup(old)) return; if (!E.stackOf.empty()) { E.undo.clear(); E.stackOf.clear(); } E.redo.clear(); std::wstring t; for (auto c : old) if (c != L'\r') t += c; E.undo.push_back({t, 0, 0, 0, nullptr, library::now});
}
static void trimUndo() {      // 300 steps, or 16 MB: every step keeps the whole text
    size_t sum = 0, keep = 0; for (auto i = E.undo.rbegin(); i != E.undo.rend() && keep < 300; ++i, ++keep) { sum += i->text.size() * sizeof(wchar_t); if (i->mine) for (auto& m : *i->mine) sum += m.second.size() * sizeof(wchar_t); if (keep && sum > 16 << 20) break; } E.undo.erase(E.undo.begin(), E.undo.end() - keep);
}
static void snapshot(int kind, UINT32 a) {      // one undo step per run of typing
    ULONGLONG now = GetTickCount64(); bool same = kind && kind == E.kind && a == E.at && now - E.when < 1500; E.kind = kind; E.when = now; if (!same) { E.undo.push_back({E.text, E.caret, E.anchor, E.id, nullptr, library::now}); trimUndo(); } E.redo.clear();
}
static void touched() {
    if (!E.edited && !E.deck && !A.path.empty()) toast(L"Editing a copy. Your file stays as it is"); if (!E.deck && library::blank(E.text)) library::now.clear(); E.edited = E.unsaved = true; E.goal = -1; layoutText();      // what is written on an empty page is another script
}
static bool replace(UINT32 a, UINT32 b, const std::wstring& t, int kind = 0, bool same = false) {      // same: the words stay, only their signs change
    if (E.text.size() + t.size() > 1 << 20) { toast(L"That is too much text"); return false; }
    const bool other = !E.deck && !same && b - a == E.text.size() && !library::blank(E.text); if (other) commit();      // all of it goes: the library keeps it as it was, and what follows is another script
    snapshot(kind, a == b ? a : b); if (other) library::now.clear(); E.text.replace(a, b - a, t); E.caret = E.anchor = a + (UINT32)t.size(); E.at = E.caret; touched(); return true;
}
static void insertText(const std::wstring& t) { std::wstring c; for (size_t i = 0; i < t.size(); i++) { if (t[i] == L'\r') { if (i + 1 == t.size() || t[i + 1] != L'\n') c += L'\n'; } else if (t[i] >= 32 || t[i] == L'\n' || t[i] == L'\t') c += t[i]; } replace(lo(), hi(), c); }
static void openSlide(int slide, bool show);
static void travel(std::vector<Step>& from, std::vector<Step>& to) {
    if (from.empty() || !E.offer.parts.empty()) return; Step s = std::move(from.back()); from.pop_back(); if (E.deck && s.id && !s.mine && !slideOf(s.id)) return;      // that slide is no longer in the deck
    if (s.mine) { E.unsaved = true; commit(); to.push_back({E.text, E.caret, E.anchor, E.id, std::make_shared<std::map<int, std::wstring>>(D.mine)}); D.mine = *s.mine; saveMine(); E.edited = true; openSlide(slideOf(s.id) ? slideOf(s.id) : E.slide, true); return; }
    if (E.deck && s.id != E.id) { commit(); openSlide(slideOf(s.id), true); }      // what is taken back can be seen
    if (!E.deck && s.script != library::now) commit();      // back into another script: this one keeps its last words
    to.push_back({E.text, E.caret, E.anchor, E.id, nullptr, library::now}); if (!E.deck) library::now = s.script; E.text = std::move(s.text); E.caret = std::min(s.caret, (UINT32)E.text.size()); E.anchor = std::min(s.anchor, (UINT32)E.text.size()); E.kind = 0; touched();
}
static void move(UINT32 p, bool keep) { E.caret = std::min(p, (UINT32)E.text.size()); if (!keep) E.anchor = E.caret; E.kind = 0; showCaret(); }
static UINT32 beside(UINT32 p, int dir) {      // whole visible characters, so a letter and its marks stay together
    if (dir < 0 ? !p : p >= E.text.size()) return p; FLOAT x, y; DWRITE_HIT_TEST_METRICS m{}; if (!E.lay || FAILED(E.lay->HitTestTextPosition(dir < 0 ? p - 1 : p, FALSE, &x, &y, &m)) || !m.length) return p + dir; return dir < 0 ? std::min(m.textPosition, p - 1) : std::max(m.textPosition + m.length, p + 1);
}
static UINT32 word(UINT32 p, int dir) {
    auto sp = [](wchar_t c) { return iswspace(c) != 0; }; UINT32 n = (UINT32)E.text.size();
    if (dir < 0) { while (p && sp(E.text[p - 1])) p--; while (p && !sp(E.text[p - 1])) p--; } else { while (p < n && !sp(E.text[p])) p++; while (p < n && sp(E.text[p])) p++; } return p;
}
static UINT32 under(float x, float y) { BOOL tr = FALSE, in; DWRITE_HIT_TEST_METRICS m{}; if (!E.lay || FAILED(E.lay->HitTestPoint(x, y, &tr, &in, &m))) return 0; UINT32 p = m.textPosition + (tr ? m.length : 0); if (tr && m.length && p <= E.text.size() && E.text[p - 1] == L'\n') p--; return std::min(p, (UINT32)E.text.size()); }
static void pointAt(float x, float y, bool keep) { move(under(x - PAD, y - writeTop() + E.scroll), keep); E.goal = -1; }
static void clickText(float x, float y) {
    ULONGLONG now = GetTickCount64(); bool near_ = std::abs(E.where.x - x) < 5 && std::abs(E.where.y - y) < 5; E.clicks = near_ && now - E.click < GetDoubleClickTime() ? E.clicks % 3 + 1 : 1; E.click = now; E.where = {(LONG)x, (LONG)y}; pointAt(x, y, GetKeyState(VK_SHIFT) < 0);
    if (E.clicks == 2) { UINT32 a = E.caret, b = a; while (a && !iswspace(E.text[a - 1])) a--; while (b < E.text.size() && !iswspace(E.text[b])) b++; E.anchor = a; E.caret = b; } if (E.clicks == 3) { E.anchor = (UINT32)lineStart(E.caret); E.caret = (UINT32)lineEnd(E.caret); } if (E.clicks > 1) A.press = NONE;
}
static void rowEdge(bool end, bool keep) {      // Home and End work on the line as it is wrapped on screen
    UINT32 n = 0, at = 0; E.lay->GetLineMetrics(nullptr, 0, &n); std::vector<DWRITE_LINE_METRICS> v(n); if (FAILED(E.lay->GetLineMetrics(v.data(), n, &n))) return;
    for (UINT32 i = 0; i < n; i++) { bool last = i + 1 == n; if (E.caret < at + v[i].length || last) { UINT32 e = at + v[i].length - v[i].newlineLength; if (!last && !v[i].newlineLength && v[i].length > 1) e--; return move(end ? e : at, keep); } at += v[i].length; }
}
static void rows(float d, bool keep) { auto p = spot(E.caret); float gx = E.goal >= 0 ? E.goal : p.x, y = p.y + d + WRITE_LINE / 2; DWRITE_TEXT_METRICS m{}; E.lay->GetMetrics(&m); move(y < 0 ? 0 : y > m.height && d > 0 && p.y + WRITE_LINE >= m.height ? (UINT32)E.text.size() : under(gx, y), keep); E.goal = gx; }
static void mark(const wchar_t* sign) {      // adds the sign to every selected line, or removes it if they all have it
    size_t a = lineStart(lo()), e = lineEnd(hi()); if (hi() > lo() && hi() > a && E.text[hi() - 1] == L'\n') e = hi() - 1; std::vector<std::wstring> lines; bool all = true; bool dots = sign[0] == L'-'; for (size_t p = a; p <= e;) { size_t q = std::min(lineEnd(p), e); lines.push_back(E.text.substr(p, q - p)); p = q + 1; }
    auto has = [&](const std::wstring& l) { return dots ? bulletAt(l) != std::wstring::npos : !l.empty() && l[0] == L'#'; }; auto blank = [](const std::wstring& l) { return l.find_first_not_of(L" \t") == std::wstring::npos; };
    for (auto& l : lines) if (!has(l) && (lines.size() == 1 || !blank(l))) all = false; std::wstring t; for (size_t i = 0; i < lines.size(); i++) { auto l = lines[i]; if (lines.size() == 1 || !blank(l)) { size_t dot = bulletAt(l), k = dot != std::wstring::npos ? l.find_first_not_of(L" \t", dot + 1) : l.find_first_not_of(L"# \t"); l = (all ? L"" : sign) + (k == std::wstring::npos ? L"" : l.substr(k)); } t += (i ? L"\n" : L"") + l; }
    replace((UINT32)a, (UINT32)e, t, 0, true);
}
static bool nextBlank(bool wrap) {      // the amber [prompts] of an outline are blanks to fill in
    size_t a = E.text.find(L'[', hi()); if (a == std::wstring::npos && wrap) a = E.text.find(L'['); if (a == std::wstring::npos) return false; size_t b = E.text.find(L']', a); if (b == std::wstring::npos || E.text.find(L'\n', a) < b) return false; E.anchor = (UINT32)a; move((UINT32)b + 1, true); return true;
}
static void typeKeyEnter() {
    size_t a = lineStart(lo()); std::wstring l = E.text.substr(a, lo() - a); size_t dot = bulletAt(l); if (dot == std::wstring::npos || lo() != hi()) { replace(lo(), hi(), L"\n"); return; }
    if (l.find_first_not_of(L" \t", dot + 1) == std::wstring::npos && lineEnd(lo()) == lo()) replace((UINT32)a, lo(), L""); else replace(lo(), hi(), L"\n" + l.substr(0, dot) + L"- ");      // Enter continues the list, Enter on an empty point ends it
}
static void typeChar(wchar_t c) { if (c == L'\r' && E.swallow) { E.swallow = false; return; } if (!E.offer.parts.empty() || concealed() || (c < 32 && c != L'\r') || c == 127) return; if (c == L'\r') return typeKeyEnter(); if (!iswspace(c) && lo() && iswspace(E.text[lo() - 1])) E.kind = 0; replace(lo(), hi(), std::wstring(1, c), 1); }      // undo goes back a word at a time
static void copyText() {
    if (lo() == hi()) return;
    bool open = false;
    for (int i = 0; i < 5 && !(open = OpenClipboard(A.h) != 0); i++) Sleep(20);
    if (!open) { A.log.record("warning", "clipboard", "OpenClipboard failed during copy", GetLastError()); toast(L"The clipboard is busy, try again"); return; }
    EmptyClipboard(); std::wstring t; for (auto c : E.text.substr(lo(), hi() - lo())) { if (c == L'\n') t += L'\r'; t += c; }
    if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (t.size() + 1) * 2)) {
        memcpy(GlobalLock(g), t.c_str(), (t.size() + 1) * 2); GlobalUnlock(g);
        if (!SetClipboardData(CF_UNICODETEXT, g)) {
            DWORD err = GetLastError();
            GlobalFree(g);
            A.log.record("warning", "clipboard", "SetClipboardData failed during copy", err);
            toast(L"This PC does not let apps copy");
        }
    }
    CloseClipboard();
}
static bool typeKey(WPARAM k) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0, alt = GetKeyState(VK_MENU) < 0; E.swallow = false;
    if (!E.offer.parts.empty()) { if (k == VK_ESCAPE) { E.offer = {}; A.dirty = true; } if (k == VK_RETURN) { E.swallow = true; writeAct(SPREAD); } return true; }
    if (k == VK_ESCAPE) { finishWrite(); return true; } if (E.deck && ctrl && !alt && !concealed() && (k == VK_NEXT || k == VK_PRIOR)) { writeAct(k == VK_NEXT ? SLIDE_NEXT : SLIDE_PREV); return true; } if (concealed() || !E.lay || alt) return false; float page = writeView() - WRITE_LINE; UINT32 a = lo(), b = hi();
    switch (k) {
    case VK_LEFT: move(ctrl ? word(E.caret, -1) : a != b && !shift ? a : beside(E.caret, -1), shift); E.goal = -1; return true; case VK_RIGHT: move(ctrl ? word(E.caret, 1) : a != b && !shift ? b : beside(E.caret, 1), shift); E.goal = -1; return true;
    case VK_UP: rows(-WRITE_LINE, shift); return true; case VK_DOWN: rows(WRITE_LINE, shift); return true; case VK_PRIOR: rows(-page, shift); return true; case VK_NEXT: rows(page, shift); return true;
    case VK_HOME: if (ctrl) move(0, shift); else rowEdge(false, shift); E.goal = -1; return true; case VK_END: if (ctrl) move((UINT32)E.text.size(), shift); else rowEdge(true, shift); E.goal = -1; return true;
    case VK_BACK: if (a == b) { if (!a) return true; bool pair = a > 1 && IS_LOW_SURROGATE(E.text[a - 1]) && IS_HIGH_SURROGATE(E.text[a - 2]); a = ctrl ? word(a, -1) : a - (pair ? 2 : 1); replace(a, b, L"", ctrl ? 0 : 2); } else replace(a, b, L""); return true;
    case VK_DELETE: if (a == b) b = ctrl ? word(b, 1) : beside(b, 1); if (a != b) replace(a, b, L""); return true; case VK_TAB: nextBlank(true); return true; case VK_RETURN: if (ctrl) { if (E.deck && (E.slide < (int)D.cards.size() || (canAdd() && E.count.words))) writeAct(SLIDE_NEXT); else finishWrite(); } return ctrl;
    }
    if (ctrl) switch (k) { case 'A': E.anchor = 0; move((UINT32)E.text.size(), true); return true; case 'C': case VK_INSERT: copyText(); return true; case 'X': if (a != b) { copyText(); replace(a, b, L""); } return true; case 'V': paste(); return true; case 'Z': if (shift) travel(E.redo, E.undo); else travel(E.undo, E.redo); return true; case 'Y': travel(E.redo, E.undo); return true; }
    return false;
}
static void stayOnTop() {
    if (!A.alwaysOnTop || choosing) return;
    SetWindowPos(A.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}      // a slide show that gets the keyboard back also comes to the front
static void takeFocus() {
    LONG_PTR ex = GetWindowLongPtrW(A.h, GWL_EXSTYLE);
    if (ex & WS_EX_NOACTIVATE) {
        SetWindowLongPtrW(A.h, GWL_EXSTYLE, ex & ~(LONG_PTR)WS_EX_NOACTIVATE);
        SetWindowPos(A.h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    HWND f = GetForegroundWindow(); if (f && f != A.h) A.before = f; SetForegroundWindow(A.h); SetFocus(A.h);
}
static int slotsFit() { return std::clamp((int)((W() - 2 * PAD + 14) / (lowDeck() ? 42 : 92)), 1, 40); }
static void openSlide(int slide, bool show) {      // show: PowerPoint goes to the same slide, so that one sees what one writes about
    if (D.cards.empty()) return; E.slide = std::clamp(slide, 1, (int)D.cards.size()); auto& c = D.cards[E.slide - 1]; E.id = c.id; E.deck = true; E.unsaved = false; E.kind = 0; E.goal = -1; E.text = pointsOf(c); E.caret = E.anchor = (UINT32)E.text.size(); E.scroll = 0; E.offer = {};
    const int fit = slotsFit(); if (E.slide - 1 < E.strip + 1) E.strip = E.slide - 2; if (E.slide > E.strip + fit - 1) E.strip = E.slide + 1 - fit; E.strip = std::clamp(E.strip, 0, std::max(0, (int)D.cards.size() - fit)); nearSlide = E.slide; if (show) goSlide = E.slide; layoutText();
}
static bool canAdd() { return E.deck && !D.doc.empty() && !D.exact && D.cards.size() < 250; }      // nobody knows how many pages it has: another one can follow
static std::vector<split::Slide> forSplit() { std::vector<split::Slide> v; for (auto& c : D.cards) v.push_back({nameOf(c), c.body}); return v; }
static void seedDeck(int slide) {
    if (E.stackOf != D.name || !E.deck) { E.undo.clear(); E.redo.clear(); E.stackOf = D.name; E.edited = false; }
    std::wstring own; for (auto c : A.ownRaw) if (c != L'\r') own += c; E.share = own != SAMPLE && split::words(own).size() > 40 && D.cards.size() > 1; wantPics = true; openSlide(slide, false);
}
static void undoOf(const std::wstring& name, const std::wstring& now) { if (E.stackOf != name) return; if (now.empty()) { E.undo.clear(); E.redo.clear(); } E.stackOf = now; }      // the steps belong to one deck, also after it got its name
static bool slideWasReloaded() {      // the deck was read again while somebody writes: stay on the slide, with the caret where it is
    int i = E.deck ? slideOf(E.id) : 0; if (!i) return false; if (E.stackOf != D.name) return false; if (E.text != pointsOf(D.cards[i - 1]) && tidy(E.text) != tidy(pointsOf(D.cards[i - 1]))) { openSlide(i, false); return true; } E.slide = i; nearSlide = i; if (!E.offer.parts.empty() && !offer(std::wstring(E.offered), E.own)) E.offer = {}; layoutText(); return true;
}
static bool offer(const std::wstring& t, bool own) {      // a whole talk was pasted: say where it would go, and ask
    auto v = forSplit(); if (canAdd()) { size_t most = 0, many = 0, cuts = 0; std::wstring rest; for (auto& l : split::lines(t)) { if (int k = split::marker(l, rest)) { many++; most = std::max(most, (size_t)k); } cuts += split::rule(l); } if (many < 2) most = cuts ? E.slide + cuts : 0; while (v.size() < std::min<size_t>(most, 250)) v.push_back({L"", L""}); }      // the talk says how many pages there are
    E.offer = split::talk(t, v, E.slide - 1, own || split::words(t).size() > std::max<size_t>(150, 30 * v.size())); if (E.offer.parts.empty()) return false; A.toastEnd = 0; E.offered = t; E.own = own; openedAt = GetTickCount64(); A.dirty = true; return true;
}
static void spread() {
    if (E.offer.parts.empty()) return; auto parts = std::move(E.offer.parts); E.offer = {}; commit(); if (!D.doc.empty()) addPages(parts.back().slide + 1); E.undo.push_back({E.text, E.caret, E.anchor, E.id, std::make_shared<std::map<int, std::wstring>>(D.mine)}); trimUndo(); E.redo.clear();
    for (auto& p : parts) if (p.slide < (int)D.cards.size()) { auto& c = D.cards[p.slide]; std::wstring t = tidy(p.text); if (t == c.notes) D.mine.erase(c.id); else D.mine[c.id] = t; } saveMine(); E.edited = true; openSlide(parts[0].slide + 1, true); toast(L"Your talk is on " + std::to_wstring(parts.size()) + L" " + units() + L". Ctrl+Z takes it back");
}
static void beginWrite(int slide) {      // slide: to write for this one, and not for the one that is open in PowerPoint
    if (A.writing || concealed()) return; ++docRun; A.playing = false; A.count = 0; A.panel = A.hover = NONE; A.writing = true; A.toastEnd = 0; E.fromTop = A.scroll <= 1; protect();
    E.offer = {}; if (A.slides && !D.cards.empty()) { int at = slide ? slide : A.slide; if (!at) if (const size_t k = (size_t)sectionNow(); k < chapters.size() && (size_t)chapters[k].second < onScript.size()) at = onScript[chapters[k].second]; seedDeck(at); E.edited = false; if (slide) goSlide = slide; }
    else {
        if (!E.stackOf.empty()) { E.undo.clear(); E.redo.clear(); E.stackOf.clear(); } E.deck = E.edited = E.unsaved = false; E.id = 0; E.kind = 0; std::wstring raw = A.slides ? A.ownRaw : A.raw; if (raw == SAMPLE) raw.clear(); E.text.clear(); for (auto c : raw) if (c != L'\r') E.text += c;
        size_t line = 0, at = 0; if (script && A.scroll > 1) { BOOL t, in; DWRITE_HIT_TEST_METRICS m{}; script->HitTestPoint(0, A.scroll + 2, &t, &in, &m); while (line + 1 < A.lines.size() && A.lines[line + 1] <= m.textPosition) line++; } while (line-- && at < E.text.size()) at = lineEnd(at) + 1;      // start on the line being read
        E.caret = E.anchor = (UINT32)std::min(A.scroll > 1 ? at : E.text.size(), E.text.size()); E.scroll = 0; E.from = library::now; layoutText();
    }
    takeFocus(); if (A.focus) registerKeys(true);      // a window that already had the keyboard is not told again that it got it
}
static void finishWrite() {
    if (!A.writing) return; if (A.dirty = true; E.deck) { A.toastEnd = 0; } commit(); if (E.deck && !D.doc.empty()) while ((int)D.cards.size() > std::max(1, D.base) && tidy(pointsOf(D.cards.back())).empty()) D.cards.pop_back(); A.writing = false; wantPics = false; E.offer = {}; A.hover = NONE; size_t line = std::count(E.text.begin(), E.text.begin() + E.caret, L'\n'); bool blank = E.text.find_first_not_of(L" \n\t") == std::wstring::npos;
    if (E.deck) { if (E.edited || D.renamed) { D.renamed = false; setScript(deckScript()); if (!D.doc.empty()) { auto k = std::lower_bound(onScript.begin(), onScript.end(), E.slide) - onScript.begin(); if (k && k < (int)A.sections.size()) A.scroll = A.target = posY(A.sections[k].pos); } else if (A.slide && A.slide <= (int)A.sections.size()) A.scroll = A.target = posY(A.sections[A.slide - 1].pos); } if (E.edited) toast(onDisk(D.name) ? L"Saved. Press play when you are ready" : L"Save your deck in PowerPoint to keep these points"); }
    else if (A.slides) leaveSlides(true); else if (E.edited) { if (E.from != library::now && !E.from.empty()) { newRun(); rehearsal::forget(); } setScript(blank ? SAMPLE : E.text); if (!blank && !E.fromTop && line < A.lines.size()) A.scroll = A.target = std::min(posY(A.lines[line]), A.layoutH); }
    E.lay.Reset(); registerKeys(false);
    if (A.mode != compat::MODE_STANDARD_WIN) {
        SetWindowLongPtrW(A.h, GWL_EXSTYLE, GetWindowLongPtrW(A.h, GWL_EXSTYLE) | WS_EX_NOACTIVATE);
        SetWindowPos(A.h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    if (GetForegroundWindow() == A.h && IsWindow(A.before) && IsWindowVisible(A.before) && !IsIconic(A.before)) { SetForegroundWindow(A.before); stayOnTop(); SetTimer(A.h, 3, 60, nullptr); } A.before = nullptr;
    DWORD a = 0; if (!shown() && (!GetWindowDisplayAffinity(A.h, &a) || a != WDA_EXCLUDEFROMCAPTURE)) protect(); A.dirty = true;
}
static const wchar_t* OUTLINE_TALK = L"# Opening\n- [the one thing they should remember]\n- [why it matters to them today]\n\n# First point\n- [the point in one sentence]\n- [an example or a number]\n\n# Second point\n- [the point in one sentence]\n- [an example or a number]\n\n# Third point\n- [the point in one sentence]\n- [an example or a number]\n\n# Close\n- [the one thing again]\n- [what you want them to do]\n";
static const wchar_t* OUTLINE_REPORT = L"# The question\n- [what the report set out to answer]\n- [who asked, and what they will decide]\n\n# What we found\n- [the main finding in one sentence]\n- [the number that shows it]\n\n# How we know\n- [the data or people behind it]\n- [what we could not check]\n\n# What we recommend\n- [the recommendation]\n- [what it costs and what it brings]\n\n# Next step\n- [who does what, by when]\n";
static void writeAct(Id id) {
    if (!E.offer.parts.empty() && id != SPREAD && id != SPREAD_NOT && id != DONE) return; if (id >= PICS0 && id <= PICS39) { if (E.deck) { commit(); openSlide(E.strip + id - PICS0 + 1, true); } return; }
    if (id == WRITE) { openedAt = GetTickCount64(); return beginWrite(); } if (!A.writing || concealed()) { if (id == DONE) finishWrite(); return; }
    switch (id) {
    case DONE: finishWrite(); break; case HEADING: mark(L"# "); break; case BULLET: mark(L"- "); break; case CUE: if (lo() != hi()) replace(lo(), hi(), L"[" + E.text.substr(lo(), hi() - lo()) + L"]", 0, true); else replace(lo(), hi(), L"[pause]"); break;
    case FRESH: openedAt = GetTickCount64(); backup(E.text); replace(0, (UINT32)E.text.size(), L""); break; case UNDO: travel(E.undo, E.redo); break; case REDO: travel(E.redo, E.undo); break;
    case TALK: case REPORT: if (replace(0, (UINT32)E.text.size(), id == TALK ? OUTLINE_TALK : OUTLINE_REPORT)) { E.caret = E.anchor = 0; E.scroll = 0; nextBlank(false); toast(L"Type over the coloured text. Tab goes to the next one"); } break;
    case DECK: commit(); if (!A.slides) { setSlides(true); if (!FindWindowW(L"PPTFrameClass", nullptr) && !FindWindowW(L"screenClass", nullptr)) { finishWrite(); setSlides(true); A.panel = SCRIPT; } } break;
    case READFILE: { const std::wstring p = D.doc; finishWrite(); openDocument(p); break; }
    case SLIDE_PREV: case SLIDE_NEXT: if (id == SLIDE_NEXT && E.slide == (int)D.cards.size() && canAdd() && E.count.words) { commit(); addPages(E.slide + 1); } else if (id == SLIDE_NEXT && E.slide == (int)D.cards.size() && canAdd()) toast(L"Write something on this page first"); if (int to = E.slide + (id == SLIDE_NEXT ? 1 : -1); E.deck && to > 0 && to <= (int)D.cards.size()) { commit(); openSlide(to, true); } break;
    case SLIDE_WORDS: if (int i = slideOf(E.id)) replace(0, (UINT32)E.text.size(), D.cards[i - 1].body); break;
    case SLIDE_BACK: if (int i = slideOf(E.id)) replace(0, (UINT32)E.text.size(), D.cards[i - 1].notes); break;
    case SLIDE_SCRIPT: { std::wstring own; for (auto c : A.ownRaw) if (c != L'\r') own += c; if (!offer(own, true)) toast(L"Your script is too short to share out"); break; }
    case SPREAD: spread(); break; case SPREAD_NOT: { std::wstring t = E.offered; E.offer = {}; insertText(t); break; } default: break;
    }
}
static void drawWriteBar(float w) {
    const float cy = barMid(); if (E.deck) { static const Tab few[] = {{BULLET, L"Point", 58}, {CUE, L"Cue", 50}, {PASTE, L"Paste my talk", 116}}; tabs(WRITES, few, 3, std::max(100.f, w / 2 - 160), cy, 34, -1); } else { static const Tab all[] = {{HEADING, L"Section", 72}, {BULLET, L"Point", 58}, {CUE, L"Cue", 50}, {FRESH, L"New", 52}}; const bool deck = A.deckOpen; tabs(WRITES, all, 4, deck ? std::max(98.f, w / 2 - 190) : w / 2 - 119, cy, 34, -1); if (deck) { float x = std::max(98.f, w / 2 - 190) + 246; pill(DECK, L"Slide notes", x, cy, w > 770 ? 98.f : 92.f); } }
    auto r = D2D1::RectF(w - 16 - 72, cy - 17, w - 16, cy + 17); A.hits.push_back({DONE, r}); { Place p(scaled(1 - .06f * pressed(DONE), mid(r))); prominent(DONE, r); label(L"Done", fUiBold.Get(), r, ink(T.onFill)); }
    const float gw = E.deck ? 74.f : 108.f, x = r.left - 10 - gw; auto g = D2D1::RectF(x, cy - 17, x + gw, cy + 17); dc->FillRoundedRectangle(round(g, 17), fg(.075f)); dc->DrawRoundedRectangle(round(g, 17), fg(.09f), 1);
    iconButton(UNDO, L"\uE7A7", x + 3, cy, 34, false, E.undo.empty() ? .35f : .90f); iconButton(REDO, L"\uE7A6", x + 37, cy, 34, false, E.redo.empty() ? .35f : .90f); if (!E.deck) iconButton(PASTE, L"\uE77F", x + 71, cy, 34);
}
static int deckSlide() { return E.deck ? E.slide : 0; }
static void check(D2D1_POINT_2F c, float r, bool done) {      // a slide that has notes, and one that still waits for them
    if (!done) { dc->DrawEllipse(D2D1::Ellipse(c, r - .8f, r - .8f), ink(1, 1, 1, .80f), 1.4f); return; }
    dc->FillEllipse(D2D1::Ellipse(c, r, r), ink(.18f, .72f, .42f)); dc->DrawLine(D2D1::Point2F(c.x - r * .45f, c.y + r * .02f), D2D1::Point2F(c.x - r * .10f, c.y + r * .38f), ink(1, 1, 1), 1.6f, roundLine.Get()); dc->DrawLine(D2D1::Point2F(c.x - r * .10f, c.y + r * .38f), D2D1::Point2F(c.x + r * .48f, c.y - r * .34f), ink(1, 1, 1), 1.6f, roundLine.Get());
}
static void drawSlides(float w) {      // the strip with all slides, and the name of the open one
    const int n = (int)D.cards.size(), fit = slotsFit(); if (!n) return; const bool low = lowDeck(); const float step = low ? 42.f : 92.f, wide = low ? 36.f : 84.f, tall = low ? 26.f : 48.f, y = barEnd() + 4; E.strip = std::clamp(E.strip, 0, std::max(0, n - fit)); picMid = E.strip + fit / 2 + 1; picSpan = fit / 2 + 6;
    const float x0 = PAD, off = motion::to(1015, E.strip * step, .38f, .08f); const int drawn = fit + 1; auto ready = [&](int i) { return i + 1 == E.slide ? E.count.words > 0 : !tidy(pointsOf(D.cards[i])).empty(); };
    dc->PushAxisAlignedClip(D2D1::RectF(x0 - 5, barEnd(), w - PAD + 9, headTop() + 2), D2D1_ANTIALIAS_MODE_ALIASED); fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    for (int i = std::max(0, (int)(off / step) - 1); i < std::min(n, (int)(off / step) + drawn + 1); i++) {
        const float x = x0 + i * step - off; auto r = D2D1::RectF(x, y, x + wide, y + tall); const bool now = i + 1 == E.slide; const Id id = i >= E.strip && i < E.strip + fit ? (Id)(PICS0 + i - E.strip) : NONE; if (id) A.hits.push_back({id, D2D1::RectF(x - 3, y - 3, x + wide + 3, y + tall + 5)}); Place p(scaled(1 - .05f * (id ? pressed(id) : 0), mid(r))); const float over = id ? heat(id) : 0;
        if (low) { dc->FillRoundedRectangle(round(r, 9), now ? keyFill() : fg(.10f + .10f * over)); const bool done = ready(i); label(std::to_wstring(i + 1), fUiBold.Get(), D2D1::RectF(r.left, r.top, r.right, r.bottom - 5), now ? keySign() : fg(.92f)); auto dot = D2D1::Point2F(mid(r).x, r.bottom - 5); if (done) dc->FillEllipse(D2D1::Ellipse(dot, 2.4f, 2.4f), ink(.18f, .74f, .44f)); else dc->DrawEllipse(D2D1::Ellipse(dot, 2, 2), now ? keySign() : fg(.6f), 1); continue; }
        if (now) dc->DrawRoundedRectangle(round(D2D1::RectF(r.left - 3, r.top - 3, r.right + 3, r.bottom + 3), 11), acc(), 2.2f);
        if (auto b = slidePicture(i + 1)) { dc->FillRoundedRectangle(round(r, 8), ink(0, 0, 0, .22f)); auto z = b->GetSize(); (void)z; drawSlidePicture(b, r, 6); if (over > .01f && !now) dc->FillRoundedRectangle(round(r, 8), ink(1, 1, 1, .14f * over)); }
        else { dc->FillRoundedRectangle(round(r, 8), fg(.10f + .08f * over)); std::wstring t = nameOf(D.cards[i]); label(t.empty() ? isSlides() ? L"Slide" : L"Page" : t, fSmall.Get(), D2D1::RectF(r.left + 5, r.top + 5, r.right - 5, r.top + 24), fg(.88f)); }      // no picture yet: its name
        auto tag = D2D1::RectF(r.left + 3, r.bottom - 18, r.left + (i > 8 ? 26.f : 20.f), r.bottom - 3); dc->FillRoundedRectangle(round(tag, 5), ink(.06f, .06f, .09f, .82f)); label(std::to_wstring(i + 1), fSmall.Get(), D2D1::RectF(tag.left, tag.top - 2, tag.right, tag.bottom + 2), ink(1, 1, 1));
        auto c = D2D1::Point2F(r.right - 10, r.bottom - 10); dc->FillEllipse(D2D1::Ellipse(c, 8, 8), ink(.06f, .06f, .09f, .82f)); check(c, 6.4f, ready(i));
    }
    fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); dc->PopAxisAlignedClip();
    if (!E.offer.parts.empty()) return; const float hy = headTop() + 2, cy = hy + 16; const bool lastOne = E.slide == n; std::wstring name = nameOf(D.cards[E.slide - 1]); float x = w - PAD + 4;
    x -= 104; { auto r = D2D1::RectF(x, cy - 14, x + 104, cy + 14); const bool more = !lastOne || canAdd(); if (more) A.hits.push_back({SLIDE_NEXT, r}); Place p(scaled(1 - .06f * pressed(SLIDE_NEXT), mid(r))); hot(r, 14, SLIDE_NEXT, .13f); label(!lastOne ? isSlides() ? L"Next slide" : L"Next page" : canAdd() ? L"Add a page" : isSlides() ? L"Last slide" : L"Last page", fUiBold.Get(), r, fg(!lastOne || (canAdd() && E.count.words) ? .97f : .62f)); }
    x -= 36; if (E.slide > 1) iconButton(SLIDE_PREV, L"\uE76B", x, cy, 32);
    std::wstring time = E.count.words ? clock(E.count.words / A.wpm * 60) : L""; if (!time.empty()) { x -= 52; trailing(time, D2D1::RectF(x, cy - 14, x + 44, cy + 14), fg(.84f)); }
    leading(name.empty() ? unitNo(E.slide) : std::to_wstring(E.slide) + L"   " + name, D2D1::RectF(PAD, cy - 14, x - 8, cy + 14), acc());
}
static void drawBlank(float w, float bottom) {      // an empty slide says what to do, and offers what is already there
    auto& c = D.cards[E.slide - 1]; const float y = writeTop(); label(std::wstring(L"Type here what you want to say on this ") + unit() + L", or paste it", fUi.Get(), D2D1::RectF(PAD + 8, y, w - PAD, y + 26), fg(.80f));
    struct Way { Id id; int art; const wchar_t *a, *b; }; std::vector<Way> v; if (!c.notes.empty()) v.push_back({SLIDE_BACK, DECK_ART, L"PowerPoint's notes", L"Bring them back"}); if (!c.body.empty()) v.push_back({SLIDE_WORDS, PENCIL_ART, L"Words on the slide", L"As points to start from"}); v.push_back({PASTE, CLIP_ART, L"Paste", isSlides() ? L"One slide or the whole talk" : L"One page or the whole talk"}); if (E.share) v.push_back({SLIDE_SCRIPT, PAGE_ART, L"My script", isSlides() ? L"Share it out over the slides" : L"Share it out over the pages"}); if (isDocument(D.doc) && !E.ready) v.push_back({READFILE, PAGE_ART, L"Read the file itself", L"Its text becomes your script"}); if (v.size() > 3) v.resize(3);
    if (bottom < y + 30 + CARD) return; const float each = std::min(230.f, (w - 2 * PAD - 16) / 3); float x = PAD; int i = 0; for (auto& q : v) { card(q.id, q.art, q.a, q.b, x, y + 32, each, false, i++); x += each + 8; }
}
static void drawOffer(float w, float bottom) {      // where a whole talk would go. Nothing is changed until it is pressed
    auto& parts = E.offer.parts; const float y = headTop() + 2, cy = y + 16; int over = 0; for (auto& p : parts) over += p.slide < (int)D.cards.size() && !tidy(pointsOf(D.cards[p.slide])).empty();
    float x = w - PAD + 4 - 148; { auto r = D2D1::RectF(x, cy - 15, x + 148, cy + 15); A.hits.push_back({SPREAD, r}); Place p(scaled(1 - .06f * pressed(SPREAD), mid(r))); prominent(SPREAD, r); label(isSlides() ? L"Put on the slides" : L"Put on the pages", fUiBold.Get(), r, ink(T.onFill)); }
    x -= 124; pill(SPREAD_NOT, isSlides() ? L"Only this slide" : L"Only this page", x, cy, 116); leading(L"This fits " + std::to_wstring(parts.size()) + L" " + units(), D2D1::RectF(PAD, cy - 14, x - 8, cy + 14), fg(1));
    label((E.offer.sure ? std::wstring(L"Look it over, then press Enter.") : std::wstring(L"My best guess, so look it over. Then press Enter.")) + (over ? L" It replaces the notes of " + std::to_wstring(over) + L" " + (over == 1 ? unit() : units()) + L"." : L"") + L" Esc cancels", fUi.Get(), D2D1::RectF(PAD, y + 34, w - PAD, y + 60), fg(.86f));
    const float row = 27, from = y + 64; const int fit = std::max(1, (int)((bottom - from - 4) / row)), n = (int)parts.size(), shown = n > fit ? fit - 1 : n; dc->PushAxisAlignedClip(D2D1::RectF(0, from - 2, w, bottom), D2D1_ANTIALIAS_MODE_ALIASED);
    for (int i = 0; i < shown; i++) { auto& p = parts[i]; Rise a(std::min(i, 8)); const float ry = from + i * row; auto r = D2D1::RectF(PAD - 6, ry, w - PAD + 6, ry + row - 3); dc->FillRoundedRectangle(round(r, 8), ground(.06f)); std::wstring t = p.text.substr(0, 260); for (auto& q : t) if (q == L'\n') q = L' '; std::wstring name = p.slide < (int)D.cards.size() ? nameOf(D.cards[p.slide]) : L""; const float nameW = isSlides() ? std::min(230.f, (w - 2 * PAD) * .34f) : 74.f; leading(name.empty() ? unitNo(p.slide + 1) : std::to_wstring(p.slide + 1) + L"   " + name, D2D1::RectF(PAD + 4, ry, PAD + nameW, ry + row - 4), acc()); label(t, fUi.Get(), D2D1::RectF(PAD + nameW + 10, ry, w - PAD - 4, ry + row - 4), fg(.92f)); }
    if (shown < n) label(L"and " + std::to_wstring(n - shown) + L" more", fUi.Get(), D2D1::RectF(PAD + 4, from + shown * row, w - PAD, from + shown * row + 24), fg(.84f)); dc->PopAxisAlignedClip();
}
static void drawEditor(float w, float top, float bottom) {
    if (E.deck) { drawSlides(w); if (!E.offer.parts.empty()) return drawOffer(w, bottom); top = writeTop() - 3; }
    if (!E.lay) return; bool blank = E.text.empty(); float oy = writeTop() - E.scroll; if (blank && E.deck) drawBlank(w, bottom);
    if (blank && !E.deck) {
        label(L"Type your speaking points here, or start with an outline.", fUi.Get(), D2D1::RectF(PAD + 8, top + 10, w - PAD, top + 36), fg(.84f)); const float each = std::min(230.f, (w - 2 * PAD - 16) / 3); float x = PAD, y = top + 46;
        card(TALK, MIC_ART, L"Presentation", L"Opening, three points, close", x, y, each, false, 0); x += each + 8; card(REPORT, STACK_ART, L"Report", L"Question, finding, next step", x, y, each, false, 1); x += each + 8; card(DECK, DECK_ART, L"My PowerPoint", L"A place for each slide", x, y, each, A.slides, 2);
        if (bottom > y + CARD + 34) label(L"Each line that starts with - is a point. Each line that starts with # is a section title.", fSmall.Get(), D2D1::RectF(PAD + 8, y + CARD + 8, w - PAD, y + CARD + 32), fg(.80f));
    }
    dc->PushAxisAlignedClip(D2D1::RectF(0, top + 1, w, bottom), D2D1_ANTIALIAS_MODE_ALIASED);
    if (lo() != hi()) { UINT32 n = 0; E.lay->HitTestTextRange(lo(), hi() - lo(), PAD, oy, nullptr, 0, &n); std::vector<DWRITE_HIT_TEST_METRICS> v(n); if (n && SUCCEEDED(E.lay->HitTestTextRange(lo(), hi() - lo(), PAD, oy, v.data(), n, &n))) for (auto& m : v) dc->FillRectangle(D2D1::RectF(m.left, m.top, m.left + std::max(m.width, 5.f), m.top + m.height), ink(tone({.36f, .52f, .86f, .75f}, {.45f, .66f, 1, .50f}))); }
    dc->DrawTextLayout(D2D1::Point2F(PAD, oy), E.lay.Get(), fg(1)); if (A.focus && caretOn()) { auto p = spot(E.caret); dc->FillRectangle(D2D1::RectF(PAD + p.x - .5f, oy + p.y + 3, PAD + p.x + 1.5f, oy + p.y + WRITE_LINE - 3), acc()); }
    dc->PopAxisAlignedClip(); A.hits.push_back({EDIT, D2D1::RectF(8, top, w - 8, bottom)});
}
static std::wstring writeStatus() {
    if (A.slides && D.cards.empty()) return D.want.empty() ? D.doc.empty() ? L"Looking for your deck in PowerPoint" : L"Reading your file" : L"Waiting for your deck in PowerPoint"; if (!A.focus) return L"Click here to keep writing";
    if (E.deck) { const bool any = E.edited || E.ready; return !onDisk(D.name) ? L"Save the deck in PowerPoint to keep these notes" : E.unsaved || stillWriting() ? L"Writing" : D.doc.empty() ? any ? L"Saved here. Your deck stays unchanged" : L"Your deck stays unchanged" : any ? L"Saved here. Your file stays unchanged" : L"Your file stays unchanged"; }
    return E.unsaved || stillWriting() ? L"Writing" : E.edited ? L"Saved" : L"Esc or Done goes back to reading";
}
static std::wstring writeCount() { wchar_t b[64]; if (E.deck) swprintf(b, 64, L"%d of %d %ls ready, %ls", E.ready, (int)D.cards.size(), units(), clock(E.allWords / A.wpm * 60).c_str()); else if (E.count.points) swprintf(b, 64, L"%d point%ls, %d words", E.count.points, E.count.points == 1 ? L"" : L"s", E.count.words); else swprintf(b, 64, L"%d words, %ls to read", E.count.words, clock(E.count.words / A.wpm * 60).c_str()); return std::wstring(b).substr(0, 39); }
static bool E_deck() { return E.deck; } static bool E_unsaved() { return E.unsaved; }
static int emptyLine() {      // for the tests: where on the screen the open slide says that it has no notes
    if (A.writing || !script || !A.slide || A.slide > (int)A.sections.size()) return 0; size_t p = A.text.find(NO_NOTES, A.sections[A.slide - 1].pos); if (p == std::wstring::npos) return 0; FLOAT px, py; DWRITE_HIT_TEST_METRICS m; if (FAILED(script->HitTestTextPosition((UINT32)p, FALSE, &px, &py, &m))) return 0;
    const float s = 96.f / A.dpi; POINT q{(LONG)((A.textX + px + 40 + X0()) / s), (LONG)((A.textY - A.scroll + py + m.height / 2) / s)}; ClientToScreen(A.h, &q); return MAKELONG(q.x, q.y);
}
static int editorState(int what) { return what == 46 ? library::ready ? (int)library::all.size() : -1 : what == 47 ? (int)rehearsal::last.total | (int)rehearsal::last.at.size() << 16 : what == 48 ? (int)rehearsal::last.pace() | rehearsal::last.skipped << 16 | (rehearsal::before.no != 0) << 17 : what == 49 ? (int)A.panel : what == 44 ? emptyLine() : what == 8 ? (int)A.writing | A.focus << 1 | E.deck << 2 | (int)(E.unsaved || stillWriting()) << 3 : what == 40 ? E.slide : what == 41 ? E.ready : what == 42 ? (int)E.offer.parts.size() | (int)E.offer.sure << 16 : what == 43 ? (int)D.pics.size() : what == 45 ? (int)D.cards.size() | (int)!D.doc.empty() << 16 | (int)D.exact << 17 | (int)!D.want.empty() << 18 | (int)choosing << 19 : what == 9 ? (int)E.text.size() : what == 10 ? (int)E.caret : what == 11 ? A.points | A.byPoint << 16 : what == 12 ? pointNow() : what == 13 ? (int)(hi() - lo()) : what == 14 ? V.f.at : what == 15 ? V.f.hits : what == 16 ? (int)speaking | (int)listening << 1 | byWords() << 2 | A.playing << 3 : what == 17 ? wordAtTop() : what == 18 ? (int)(-10 * micLevel) : what == 19 ? (micOn() ? (int)micSays().v | micSays().other << 4 | A.meter << 5 | A.voice << 6 : -1) : what == 20 ? (int)(-10 * meter.voiceLevel()) : what == 21 ? [] { std::lock_guard<std::mutex> l(micLock); return (int)mics.all.size() | (mics.use + 1) << 8 | (mics.call + 1) << 16; }() : what == 22 ? (int)(1000 * meter.bar(0)) : what == 23 ? meter.peak() : what == 24 ? (int)glass::error : what == 25 ? (int)motion::moving : what == 26 ? (int)frost : what == 27 ? (int)(100 * motion::all[TIP_].x) : what == 28 ? (int)A.size : what == 29 ? (int)std::lround(100 * A.glass) : what == 30 ? (int)(100 * clear_) : what == 31 ? [] { BOOL in, tr; DWRITE_HIT_TEST_METRICS q; return script && SUCCEEDED(script->HitTestPoint(0, A.target + 1, &tr, &in, &q)) ? (int)q.textPosition : -1; }() : 0; }
static int editorChar(UINT i) { const std::wstring& t = A.writing ? E.text : A.raw; return i < t.size() ? t[i] : 0; }

static bool localReadKey(WPARAM k) {
    if (concealed()) return false;
    bool ctrl = GetKeyState(VK_CONTROL) < 0, alt = GetKeyState(VK_MENU) < 0;
    if (alt) return false;
    switch (k) {
    case VK_SPACE: play(); return true;
    case VK_UP: if (A.byPoint) step(-1); else scrollBy(-A.size * 1.42f); return true;
    case VK_DOWN: if (A.byPoint) step(1); else scrollBy(A.size * 1.42f); return true;
    case VK_PRIOR: jump(-1); return true;
    case VK_NEXT: jump(1); return true;
    case 'R': if (!ctrl) { reset(); return true; } break;
    case 'L': if (!ctrl) { setLock(!A.locked); return true; } break;
    case 'V': if (ctrl) { paste(); return true; } break;
    }
    return false;
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    float s = 96.f / A.dpi, x = GET_X_LPARAM(lp) * s - X0(), y = GET_Y_LPARAM(lp) * s;
    switch (m) {
    case WM_MOUSEACTIVATE: return (A.writing || A.mode == compat::MODE_STANDARD_WIN) ? MA_ACTIVATE : MA_NOACTIVATE;
    case WM_ACTIVATE:
        A.focus = LOWORD(wp) != WA_INACTIVE;
        registerKeys(A.focus && A.writing);
        A.log.record("info", "focus", A.focus ? "Window activated" : "Window deactivated");
        if (A.focus) SetFocus(h);
        else {
            if (A.writing) commit();
            if (A.pauseOnFocusLoss && A.playing) { A.playing = false; A.log.record("info", "focus", "Paused playback on focus loss"); }
        }
        A.dirty = true; return 0;
    case WM_SETFOCUS:
        A.focus = true; A.log.record("info", "focus", "WM_SETFOCUS received"); A.dirty = true; return 0;
    case WM_KILLFOCUS:
        A.focus = false; A.log.record("info", "focus", "WM_KILLFOCUS received");
        if (A.writing) commit();
        if (A.pauseOnFocusLoss && A.playing) { A.playing = false; A.log.record("info", "focus", "Paused playback on WM_KILLFOCUS"); }
        A.dirty = true; return 0;
    case WM_ENTERSIZEMOVE: SetTimer(h, 7, 15, nullptr); return 0; case WM_EXITSIZEMOVE: KillTimer(h, 7); A.dirty = true; return 0;      // Windows has its own loop while it moves a window, so ours does not draw
    case WM_SYSCOMMAND: if ((wp & 0xFFF0) == SC_KEYMENU && !lp) return 0; break;      // Alt alone would open a menu that this window does not have, and the next key would be lost in it. Alt+Space still works
    case WM_NCPAINT: return 0; case WM_NCACTIVATE: return DefWindowProcW(h, m, wp, -1);      // there is no frame to paint
    case WM_GETMINMAXINFO: if (A.open) {      // maximized, it covers what other windows cover, and never the taskbar
        auto i = (MINMAXINFO*)lp; MONITORINFO mi{sizeof mi}; if (!GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi)) break; const RECT &a = mi.rcWork, &b = mi.rcMonitor;
        i->ptMaxPosition = {a.left - b.left, a.top - b.top}; i->ptMaxSize = {a.right - a.left, a.bottom - a.top - (EqualRect(&a, &b) ? 1 : 0)};      // one line short, or a taskbar that hides itself could not come back
        i->ptMinTrackSize = {MulDiv((int)MIN_W, A.dpi, 96), MulDiv((int)MIN_H, A.dpi, 96)}; return 0; } break;
    case WM_NCHITTEST: if (A.open && !A.locked) return HTCLIENT; if ((A.locked || A.hidden) && A.layeredFallback) return HTTRANSPARENT; break;
    case WM_CHAR: if (A.writing) typeChar((wchar_t)wp); return 0;
    case WM_KEYDOWN: if (A.writing ? typeKey(wp) : localReadKey(wp)) return 0; break;
    case WM_NCCALCSIZE: if (wp) return 0; break;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(h, nullptr); A.dirty = true; return 0;
    case WM_SETCURSOR: return TRUE;
    case WM_MOUSEMOVE: {      // giving the keyboard back can end the mouse capture in the middle of a click, so the button itself decides when a press is over
        if (!(wp & MK_LBUTTON)) A.press = NONE;
        A.mouse = D2D1::Point2F(x, y); if (!A.playing && !A.locked) A.dirty = true;      // the glass is lit where the pointer is
        if (A.press == SLIDER || A.press == SLIDER2) { slideTo(A.press == SLIDER2, x); return 0; } if (A.press == SEEK) { seekTo(x); return 0; }
        if (A.press == DRAG || sides(A.press)) {
            POINT p; GetCursorPos(&p); int dx = p.x - A.grab.x, dy = p.y - A.grab.y; RECT r = A.grabRect; int rw = r.right - r.left, rh = r.bottom - r.top;
            if (A.press == DRAG) SetWindowPos(h, nullptr, r.left + dx, r.top + dy, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            else {      // the opposite side stays where it is
                const int by = sides(A.press), lw = MulDiv((int)MIN_W, A.dpi, 96), lh = MulDiv((int)MIN_H, A.dpi, 96), nw = std::max(lw, rw + (by & 4 ? dx : by & 1 ? -dx : 0)), nh = std::max(lh, rh + (by & 8 ? dy : by & 2 ? -dy : 0));
                SetWindowPos(h, nullptr, by & 1 ? r.right - nw : r.left, by & 2 ? r.bottom - nh : r.top, nw, nh, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            return 0;
        }
        if (A.press == EDIT) { pointAt(x, y, true); return 0; }
        Id id = hitTest(x, y); if (id != A.hover) { A.hover = id; A.used = false; A.hoverAt = GetTickCount64(); SetTimer(h, 4, 450, nullptr); A.dirty = true; } TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t);
        // Captures do contain the pointer, so it stays an arrow: a hand over nothing would give the buttons away.
        SetCursor(LoadCursor(nullptr, id == SIZE_RB || id == SIZE_LT ? IDC_SIZENWSE : id == SIZE_LB || id == SIZE_RT ? IDC_SIZENESW : id == SIZE_R || id == SIZE_L ? IDC_SIZEWE : id == SIZE_B || id == SIZE_U ? IDC_SIZENS : IDC_ARROW)); return 0; }
    case WM_MOUSELEAVE: A.hover = NONE; A.dirty = true; return 0;
    case WM_LBUTTONDOWN: A.press = hitTest(x, y); if (A.open && (A.press == DRAG || sides(A.press))) {      // Windows moves and sizes a normal window itself, so that it snaps to the edges of the screen
            static ULONGLONG last = 0; static POINT was{}; POINT p; GetCursorPos(&p); const ULONGLONG now = GetTickCount64(); const bool twice = A.press == DRAG && now - last < GetDoubleClickTime() && std::abs(p.x - was.x) < 5 && std::abs(p.y - was.y) < 5; last = twice ? 0 : now; was = p;
            const int side = IsZoomed(h) ? 0 : sides(A.press); static const int codes[] = {HTCAPTION, HTLEFT, HTTOP, HTTOPLEFT, HTRIGHT, 0, HTTOPRIGHT, 0, HTBOTTOM, HTBOTTOMLEFT, 0, 0, HTBOTTOMRIGHT}; A.press = NONE; A.dirty = true;
            if (twice) { act(ZOOM); return 0; } SendMessageW(h, WM_NCLBUTTONDOWN, codes[side], MAKELPARAM(p.x, p.y)); rescue(); save(); return 0;
        } SetCapture(h); A.grab = POINT{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ClientToScreen(h, &A.grab); GetWindowRect(h, &A.grabRect); if (A.press == EDIT) clickText(x, y); if (A.press == SLIDER || A.press == SLIDER2) slideTo(A.press == SLIDER2, x); if (A.press == SEEK) seekTo(x); A.mouse = D2D1::Point2F(x, y); A.dirty = true; return 0;
    case WM_LBUTTONUP: { if (A.press == DRAG || sides(A.press)) proc(h, WM_MOUSEMOVE, MK_LBUTTON, lp); Id p = A.press; A.press = NONE; A.used = true; ReleaseCapture(); if (p == hitTest(x, y)) { if (p == BODY) goTo(x, y); else act(p); } if (p == DRAG) rescue(); if (p == DRAG || p == SLIDER || p == SLIDER2 || sides(p)) save(); A.dirty = true; return 0; }
    case WM_MOUSEWHEEL: if (!A.writing && (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL)) { nudgeSize(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 2.f : -2.f); save(); return 0; } if (A.writing && E.deck) { POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(h, &p); if (p.y * s < headTop()) { E.strip = std::clamp(E.strip + (GET_WHEEL_DELTA_WPARAM(wp) > 0 ? -1 : 1), 0, std::max(0, (int)D.cards.size() - slotsFit())); A.dirty = true; return 0; } } if (A.writing) { scrollText(-GET_WHEEL_DELTA_WPARAM(wp) / 120.f * 80); return 0; } { POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(h, &p); Id over = hitTest(p.x * s - X0(), p.y * s); if (A.panel == OPENFILE && over >= FILE0) { A.fileTop -= GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; A.dirty = true; return 0; } if ((A.panel == LIBRARY || A.panel == RUN) && over != BODY) { int& at = A.panel == RUN ? A.runTop : library::top; at -= GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; library::armed = -1; A.dirty = true; return 0; } if (A.panel == MIC && over >= MIC0 && over <= MIC9) { A.micTop -= GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; A.dirty = true; return 0; } } scrollBy(-GET_WHEEL_DELTA_WPARAM(wp) / 120.f * A.size * 1.42f * 1.5f); return 0;
    case WM_HOTKEY: if (wp == 14) { if (A.writing && !A.focus) { takeFocus(); return 0; } if (A.hidden) setHidden(false); if (A.locked) setLock(false); beginWrite(); return 0; } finishWrite(); switch (wp) { case 1: play(); break; case 2: if (A.byPoint) step(-1); else scrollBy(-A.size * 1.42f); break; case 3: if (A.byPoint) step(1); else scrollBy(A.size * 1.42f); break; case 4: setLock(!A.locked); break; case 5: setHidden(!A.hidden); break; case 6: reset(); break; case 7: nudgeSize(2); break; case 8: nudgeSize(-2); break; case 9: jump(1); break; case 10: jump(-1); break; case 11: snap(); break; case 12: setVoice(!A.voice); break; case 13: setSlides(!A.slides); break; case 15: if (A.voice && A.meter) act(MICOFF); else { setMeter(!A.meter); toast(A.meter ? L"Listening to your microphone" : L"Microphone off"); } break; } return 0;
    case WM_DROPFILES: { std::wstring p(DragQueryFileW((HDROP)wp, 0, nullptr, 0) + 1, 0); p.resize(DragQueryFileW((HDROP)wp, 0, &p[0], (UINT)p.size())); if (!p.empty()) showFile(p); DragFinish((HDROP)wp); return 0; }
    case WM_TIMER:
        if (wp == 7) { draw(); return 0; } if (wp == 1) checkCapture(); if (wp == 3) { KillTimer(h, 3); stayOnTop(); } if (wp == 4 || wp == 6) { KillTimer(h, wp); A.dirty = true; } if (wp == 5) { KillTimer(h, 5); if (!A.hidden) setHidden(true); }
        if (wp == 2) {
            checkDisplays(); stayOnTop(); if (A.panel == WAITING) A.dirty = true; if (A.panel == SCRIPT || (A.writing && !A.slides)) if (bool open = FindWindowW(L"PPTFrameClass", nullptr) || FindWindowW(L"screenClass", nullptr); open != A.deckOpen) { A.deckOpen = open; A.dirty = true; }
            if (A.gfxFailCount > 0 && A.gfxFailCount < 5 && GetTickCount64() - A.lastGfxRetry >= 1500) {
                recoverGraphics();
            }
            if (A.writing) commit(); else if (!A.path.empty()) { WIN32_FILE_ATTRIBUTE_DATA d; if (GetFileAttributesExW(A.path.c_str(), GetFileExInfoStandard, &d) && (CompareFileTime(&d.ftLastWriteTime, &A.stamp) != 0 || d.nFileSizeLow != A.stampSize)) openPath(A.path, true); }
        }
        return 0;
    case WM_DISPLAYCHANGE: checkDisplays(); rescue(); if (!shown()) protect(); return 0;
    case WM_SETTINGCHANGE: motion::readSettings(); if (wp == SPI_SETWORKAREA) { checkDisplays(); rescue(); } return 0;
    case WM_DWMCOMPOSITIONCHANGED: if (!shown()) protect(); A.dirty = true; return 0;
    case WM_APP + 10: onDeck((Deck*)lp); return 0;
    case WM_APP + 23: { auto s = (watch::Seen*)lp; if ((int)wp == watchRun) onSigns(*s); delete s; return 0; }
    case WM_APP + 24: if (!A.test) break; if (wp) { watch::Seen s; for (unsigned b = 1; b < 64; b *= 2) if (lp & b) s.add((watch::Sign)b, std::to_wstring(wp)); onSigns(s); } return (int)A.open | (GetTickCount64() < A.armed) << 1 | (int)A.gone << 2 | A.shield << 4;      // for the tests
    case WM_APP + 25: onPicked((files::Picked*)lp); return 0;
    case WM_APP + 26: if ((int)wp != deckRun || !A.slides) return 0; if (!D.want.empty()) { const std::wstring p = D.want; showPages(p, false); } toast(L"No app could open that file. You can still write for it here"); return 0;
    case WM_APP + 22: onLook((Look*)lp); return 0;
    case WM_APP + 14: { auto h = (voice::Heard*)lp; if (LOWORD(wp) == (WORD)micRun && HIWORD(wp) == (WORD)scriptRun) onHeard(*h); delete h; return 0; }
    case WM_APP + 16: if (A.open) { if (IsIconic(h)) ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); } if (A.hidden) setHidden(false); if (A.locked) setLock(false); checkDisplays(); toast(L"VeilPrompter is already open"); return 0;
    case WM_APP + 18: { auto d = (std::vector<Doc>*)lp; if ((wp != 0) == A.decks) { docs = std::move(*d); docsReady = true; } delete d; A.dirty = true; return 0; }
    case WM_APP + 27: { auto v = (std::vector<library::Item>*)lp; if ((int)wp == library::run) { library::all = std::move(*v); library::ready = true; } delete v; A.dirty = true; return 0; }
    case WM_APP + 13: if ((int)wp != docRun) { delete (std::wstring*)lp; return 0; } onDocument((std::wstring*)lp); return 0;
    case WM_APP + 17: if (!wp) { if (A.writing) E.unsaved = true; toast(L"Your script could not be saved. Is the disk full?"); } A.dirty = true; return 0;      // the worker has written the script, or could not
    case WM_APP + 12: onPaste(wp != 0, (std::wstring*)lp); return 0;
    case WM_APP + 11: if ((int)wp == micRun && A.voice) { A.voice = false; startMic(); toast((HRESULT)lp == E_ACCESSDENIED ? L"Windows is blocking the microphone. Steady scrolling" : L"No microphone available. Steady scrolling"); } return 0;
    case WM_DPICHANGED: { A.dpi = HIWORD(wp); RECT* r = (RECT*)lp; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); buildLayout(); layoutText(); if (A.press != DRAG) rescue(); return 0; }
    case WM_SIZE:
        if (LOWORD(lp) > 0 && HIWORD(lp) > 0) {
            if (chain && dc) {
                dc->SetTarget(nullptr);
                HRESULT rhr = chain->ResizeBuffers(0, LOWORD(lp), HIWORD(lp), DXGI_FORMAT_UNKNOWN, 0);
#ifdef CAPTURE_CONTROL
                if (testLose == 2) { testLose = 0; rhr = DXGI_ERROR_DEVICE_REMOVED; }
#endif
                if (rhr == DXGI_ERROR_DEVICE_REMOVED || rhr == DXGI_ERROR_DEVICE_RESET) {
                    A.log.record("warning", "graphics", "Device lost while resizing; resetting graphics pipeline", 0, rhr);
                    recoverGraphics();
                }
            }
            buildLayout(); layoutText(); draw();
        }
        return 0;
    case WM_APP + 1: if (!A.test) break; return A.shield | (A.playing << 4) | (A.locked << 5) | (A.hidden << 6) | (concealed() << 7) | ((int)A.scroll << 8);      // read by the test harness
    case WM_APP + 5: if (!A.test) break; { static int at = 0; short b[voice::RATE / 50]; for (short& v : b) v = (short)std::clamp(std::pow(10.f, -(float)(int)wp / 20) * 46000 * ((at++ % 107) / 107.f - .5f) * 1.2f, -32768.f, 32767.f); speaking = heardBlock(testGate, b); return speaking; }      // feeds 20 ms of a hum at this loudness to the speech detector
    case WM_APP + 6: if (!A.test) break; return wp == 0 ? A.slide : wp == 1 ? (int)A.wpm : wp == 2 ? (int)A.voice | A.slides << 1 | A.mirror << 2 | A.flip << 3 | A.align << 4 | A.inkId << 8 | A.paperId << 12 : wp == 3 ? (int)A.sections.size() : wp == 4 ? (int)posY(A.slide ? A.sections[A.slide - 1].pos : 0) : wp == 5 ? (int)slideEnd() : wp == 6 ? A.holding : wp == 7 ? (int)A.target : editorState((int)wp);
    case WM_APP + 4: return A.test ? A.words : 0;
    case WM_APP + 7: return A.test ? editorChar((UINT)wp) : 0;      // active only when TELEPROMPTER_TEST is set for probe/apptest.cpp
#ifdef CAPTURE_CONTROL
    case WM_APP + 15: testGo = true; return testStart ? (LRESULT)(GetTickCount64() - testStart) : -1;      // starts the recording, and tells how far it is
    case WM_APP + 20: testFailInit = (int)lp; testLose = (int)wp; A.dirty = true; return 0;
    case WM_APP + 21: return wp ? (LRESULT)testFrame : A.gfxFailCount;      // how the last frame ended, or how many recoveries have failed in a row
    case WM_APP + 3: SetWindowDisplayAffinity(h, WDA_NONE); return 0;      // simulates Windows dropping the protection
#endif
    case WM_APP + 2: if (!A.test) break; for (auto& t : A.hits) if (t.id == (Id)wp) { POINT p{(LONG)(((t.r.left + t.r.right) / 2 + X0()) / s), (LONG)((t.r.top + t.r.bottom) / 2 / s)}; ClientToScreen(h, &p); return MAKELRESULT(p.x, p.y); } return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_QUERYENDSESSION: save(); allWritten(); return TRUE;
    case WM_ENDSESSION: if (wp) { save(); allWritten(); WritePrivateProfileStringW(L"hud", L"cleanExit", L"1", (dataDir() + L"\\settings.ini").c_str()); } return 0;
    case WM_DESTROY: ++watchRun;
        save(); allWritten();
        A.globalHotkeys = false; registerKeys(false);
        if (dotBmp) { DeleteObject(dotBmp); dotBmp = nullptr; }
        if (dotMemDc) { DeleteDC(dotMemDc); dotMemDc = nullptr; }
        WritePrivateProfileStringW(L"hud", L"cleanExit", L"1", (dataDir() + L"\\settings.ini").c_str());
        A.log.record("info", "lifecycle", "Graceful window shutdown completed");
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

// Workers may still be listening, or waiting for PowerPoint. Returning from wWinMain would take apart what they are using, so the
// process ends without that. Everything is on disk by now.
[[noreturn]] static void leave() {
    ++micRun; ++watchRun; const int last = deckRun++; for (int i = 0; i < 50 && deckThreads; i++) Sleep(10); DeleteFileW(picFile(last).c_str()); ExitProcess(0);      // no picture of a slide stays behind
}

// The first Hindi letter or emoji makes Windows look for a font that has it, and then read that font from the disk. On a PC that was
// just started that can take seconds. So draw them once in the background, into a picture nobody sees, before anyone types one.
static void warmFonts() {
    std::thread([f = dw, font = uiFont] {
        for (const wchar_t* n : {L"d2d1.dll", L"dwrite.dll", L"d3d11.dll", L"dxgi.dll"}) if (auto base = (BYTE*)GetModuleHandleW(n)) {      // Windows reads its drawing code from the disk piece by piece, when it is first used: ask for all of it now
            auto nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew); WIN32_MEMORY_RANGE_ENTRY e{base, nt->OptionalHeader.SizeOfImage}; PrefetchVirtualMemory(GetCurrentProcess(), 1, &e, 0);
        }
        const wchar_t t[] = L"\x0928\x092E\x0938\x094D\x0924\x0947 \x4E2D \x0627 \xD83D\xDE00"; ComPtr<IDWriteTextFormat> n; ComPtr<IDWriteTextLayout> l;
        if (FAILED(f->CreateTextFormat(font.c_str(), nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 18, L"", &n)) || FAILED(f->CreateTextLayout(t, ARRAYSIZE(t) - 1, n.Get(), 400, 40, &l))) return;
        ComPtr<ID2D1Factory> g; ComPtr<ID2D1DCRenderTarget> rt; ComPtr<ID2D1SolidColorBrush> b; BITMAPINFO bi{{sizeof(BITMAPINFOHEADER), 400, -40, 1, 32}}; void* bits; RECT r{0, 0, 400, 40};
        HDC mem = CreateCompatibleDC(nullptr); HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); HGDIOBJ old = SelectObject(mem, bmp);
        auto props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
        if (bmp && SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, g.GetAddressOf())) && SUCCEEDED(g->CreateDCRenderTarget(&props, &rt)) && SUCCEEDED(rt->BindDC(mem, &r)) && SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &b))) { rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); rt->BeginDraw(); rt->DrawTextLayout(D2D1::Point2F(0, 0), l.Get(), b.Get()); rt->EndDraw(); }
        rt.Reset(); SelectObject(mem, old); if (bmp) DeleteObject(bmp); DeleteDC(mem);
    }).detach();
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    const wchar_t* name = apart().empty() ? L"TeleprompterHud" : L"TeleprompterHudTest"; CreateMutexW(nullptr, FALSE, (std::wstring(L"Local\\") + name).c_str()); const bool twice = GetLastError() == ERROR_ALREADY_EXISTS;
#ifdef CAPTURE_CONTROL
    if (!GetEnvironmentVariableW(L"TELEPROMPTER_WAV", nullptr, 0))      // the voice tests run side by side
#endif
    if (twice) { if (HWND h = FindWindowW(name, nullptr)) { DWORD id = 0; GetWindowThreadProcessId(h, &id); AllowSetForegroundWindow(id); SendMessageTimeoutW(h, WM_APP + 16, 0, 0, SMTO_ABORTIFHUNG, 500, nullptr); } return 0; }      // opened again from the Start menu: bring back the one that is running
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    A.elevated = compat::isProcessElevated();
    {
        compat::OsBuildInfo os = compat::queryOsBuild();
        wchar_t ob[48];
        swprintf(ob, 48, L"%lu.%lu.%lu", os.major, os.minor, os.build);
        A.osVersionStr = ob;
    }
    std::wstring file, exportDiagPath; bool clearDiag = false; int n; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &n); for (int i = 1; i < n; i++) {
#ifdef CAPTURE_CONTROL
        if (!wcscmp(av[i], L"--visible")) { showInCaptures = true; continue; }
        if (!wcscmp(av[i], L"--listing")) { showInCaptures = listing = true; continue; }      // for pictures of the window as its user sees it
        if (!wcscmp(av[i], L"--duplicated")) { pretendDuplicated = true; continue; }
#endif
        if (!wcscmp(av[i], L"--diagnostics")) { A.log.setEnabled(true); continue; }
        if (!wcscmp(av[i], L"--no-speech")) { A.allowSpeech = false; continue; }
        if (!wcscmp(av[i], L"--clear-diagnostics")) { clearDiag = true; continue; }
        if (!wcscmp(av[i], L"--export-diagnostics") && i + 1 < n) { A.log.setEnabled(true); exportDiagPath = av[++i]; continue; }
        file = av[i];
    }
    LocalFree(av);
    if (clearDiag) diag::Logger::deleteDiagnosticsFiles(dataDir());
    A.test = GetEnvironmentVariableW(L"TELEPROMPTER_TEST", nullptr, 0) != 0;
    { wchar_t tid[128] = L""; GetEnvironmentVariableW(L"TELEPROMPTER_TEST_ID", tid, 128); A.testId = tid; }
    std::wstring ini = dataDir() + L"\\settings.ini"; auto num = [&](const wchar_t* k, int d) { return (float)GetPrivateProfileIntW(L"hud", k, d, ini.c_str()); };
    int prevClean = GetPrivateProfileIntW(L"hud", L"cleanExit", 1, ini.c_str());
    WritePrivateProfileStringW(L"hud", L"cleanExit", L"0", ini.c_str());
    if (prevClean == 0) A.log.record("recovery", "lifecycle", "Previous session did not exit cleanly; recovered persisted script/settings");
    A.size = std::clamp(num(L"size", 30), TEXT_MIN, TEXT_MAX); A.alpha = std::clamp(num(L"opacity", 86) / 100, ALPHA_MIN, 1.f); A.glass = std::clamp(num(L"glass", 35) / 100, GLASS_MIN, GLASS_MAX); A.wpm = std::clamp(num(L"wpm", 130), WPM_MIN, WPM_MAX);
    A.margin = std::clamp(num(L"margin", 0), 0.f, MARGIN_MAX); A.length = std::clamp(num(L"length", 0), 0.f, LENGTH_MAX); A.align = std::clamp((int)num(L"align", 0), 0, 2); A.inkId = std::clamp((int)num(L"ink", 0), 0, 4); A.paperId = std::clamp((int)num(L"paper", num(L"design", 0) < 2 ? 4 : 0), 0, 4); const bool older = num(L"design", 0) < 2; if (older && !A.paperId) A.paperId = 4; if (older && THEMES[A.paperId].light > .5f && A.alpha < .94f) A.alpha = .94f; A.mirror = num(L"mirror", 0) != 0; A.flip = num(L"flip", 0) != 0; A.countdown = num(L"countdown", 1) != 0; A.meter = num(L"meter", 0) != 0;
    A.mode = (compat::PresentationMode)std::clamp((int)num(L"mode", 0), 0, 2);
    A.alwaysOnTop = num(L"topmost", A.mode == compat::MODE_STANDARD_WIN ? 0 : 1) != 0;
    A.globalHotkeys = num(L"hotkeys", 1) != 0; A.hideTold = num(L"hidetold", 0) != 0; A.tall = num(L"tall", 0); A.modeBefore = (int)num(L"modebefore", 0);
    A.pauseOnFocusLoss = num(L"pauseonblur", 0) != 0;
    A.identifyCallApps = num(L"callapps", 1) != 0;
    if (A.allowSpeech) A.allowSpeech = num(L"voiceallowed", 1) != 0;
    { wchar_t b[256]; GetPrivateProfileStringW(L"hud", L"mic", L"", b, 256, ini.c_str()); A.micId = b; }
    MONITORINFO mi{sizeof mi}; HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY); GetMonitorInfoW(mon, &mi); UINT sys = GetDpiForSystem(); const int wa = mi.rcWork.right - mi.rcWork.left, ha = mi.rcWork.bottom - mi.rcWork.top; int w = std::max(MulDiv((int)MIN_W, sys, 96), std::min(MulDiv(1040, sys, 96), wa * 9 / 10)), h = std::max(MulDiv(360, sys, 96), std::min(MulDiv(640, sys, 96), ha * 3 / 4)), x = (mi.rcWork.left + mi.rcWork.right - w) / 2, y = mi.rcWork.top + MulDiv(4, sys, 96); const int wide0 = w, tall0 = h;
    wchar_t rb[128]; GetPrivateProfileStringW(L"hud", L"rect", L"", rb, 128, ini.c_str()); int a, b, c, d; if (swscanf(rb, L"%d %d %d %d", &a, &b, &c, &d) == 4 && c >= 300 && d >= 100) { RECT r{a, b, a + c, b + d}; if (MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) { x = a; y = b; w = std::max(c, MulDiv((int)MIN_W, sys, 96)); h = std::max(d, MulDiv((int)MIN_H, sys, 96)); if (older && A.mode != compat::MODE_COMPACT_BAR && h < MulDiv(430, sys, 96)) { w = std::max(w, wide0); h = tall0; x = std::max((int)mi.rcWork.left, std::min(x, (int)mi.rcWork.right - w)); } } }      // the first start of this design: the old window was too low to find a line again
    ImmDisableIME(GetCurrentThreadId());      // its suggestion list would be a second window that captures can see
    if (A.mode == compat::MODE_STANDARD_WIN) A.mode = compat::MODE_OVERLAY_HUD, A.alwaysOnTop = true;      // older versions kept it. A normal window can be seen by others, so it is asked for each time
    WNDCLASSW wc{}; wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = name; RegisterClassW(&wc);
    DWORD initEx = (A.mode == compat::MODE_STANDARD_WIN ? WS_EX_APPWINDOW : (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) | (A.alwaysOnTop ? WS_EX_TOPMOST : 0) | WS_EX_NOREDIRECTIONBITMAP;
    A.h = CreateWindowExW(initEx, name, L"VeilPrompter", WS_POPUP, x, y, w, h, nullptr, nullptr, inst, nullptr); if (!A.h) return 1;
    for (int big = 0; big < 2; big++) if (HANDLE i = LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetricsForDpi(big ? SM_CXICON : SM_CXSMICON, GetDpiForWindow(A.h)), GetSystemMetricsForDpi(big ? SM_CYICON : SM_CYSMICON, GetDpiForWindow(A.h)), LR_SHARED)) SendMessageW(A.h, WM_SETICON, big ? ICON_BIG : ICON_SMALL, (LPARAM)i);      // for the taskbar and Alt+Tab, while it is a normal window
    protect(); A.dpi = GetDpiForWindow(A.h); if (!initGraphics()) return 2; motion::readSettings(); glass::start(A.h, compat::queryOsBuild().build); if (FAILED(glass::error)) A.log.record("warning", "graphics", "Frosted glass is not available", 0, glass::error); checkDisplays(); rescue(); std::wstring t;
    const bool landing = file.empty() && (!A.test || GetEnvironmentVariableW(L"TELEPROMPTER_LANDING", nullptr, 0));      // every start begins with the file to show, also when there is a script from the last time: Play still goes on with that one
    if (file.empty()) { wchar_t p[MAX_PATH]; GetPrivateProfileStringW(L"hud", L"file", L"", p, MAX_PATH, ini.c_str()); file = p; }
    if (file.empty() || !openPath(file)) { if (readFile(dataDir() + L"\\script.txt", t, nullptr) && !t.empty() && t.rfind(L"# Welcome\nThis window is on your screen", 0)) { setScript(t); library::recognize(); if (library::now.empty()) library::keep(A.raw, false); } else setScript(SAMPLE); }      // the second: the welcome text of older versions
    if (!isDocument(file)) { A.toast.clear(); A.toastEnd = 0; } DragAcceptFiles(A.h, TRUE); registerKeys(); if (sample || landing) { A.panel = SCRIPT; findDocs(false); library::find(); } draw();
    ShowWindow(A.h, A.mode == compat::MODE_STANDARD_WIN ? SW_SHOW : SW_SHOWNOACTIVATE);
    if (!exportDiagPath.empty()) {
        syncDiagSnapshot();
        A.log.exportJsonFile(exportDiagPath);
        A.log.exportCsvFile(exportDiagPath + L".csv");
    }
    warmFonts(); SetTimer(A.h, 1, 500, nullptr); SetTimer(A.h, 2, 1000, nullptr); if (A.meter) startMic();
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); MSG m; bool toastOn = false;
    for (;;) {
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) leave(); TranslateMessage(&m); DispatchMessageW(&m); }
        QueryPerformanceCounter(&t1); float dt = std::min(.1f, (float)(t1.QuadPart - t0.QuadPart) / f.QuadPart); t0 = t1;
        if (A.playing && A.count > 0) { A.count = std::max(0.f, A.count - dt); A.dirty = true; }
        else if (A.playing && byWords()) { const float was = A.target; A.elapsed += dt; A.pace = 0; A.holding = false; followWords(dt); tickRun(dt, was); if (!A.playing) endRun(true); }
        else if (A.playing) {
            const float was = A.target;
            if (A.voice && listening && speaking) V.since += dt;
            A.elapsed += dt; A.pace += ((!A.voice || speaking ? 1.f : 0.f) - A.pace) * (1 - std::exp(-dt * 6)); double secs = talkSeconds(); float v = secs > 0 ? (float)(A.layoutH / secs) * A.pace : 0, end = slideEnd(); A.holding = A.slides && A.slide < (int)A.sections.size() && A.target >= end - 1;
            if (A.target < end) { float step = std::min(v * dt, end - A.target); A.scroll += step; A.target += step; } if (A.target >= A.layoutH) { A.target = A.scroll = A.layoutH; A.playing = false; } tickRun(dt, was); if (!A.playing) endRun(true); A.dirty = true;
        }
        if (std::fabs(A.target - A.scroll) > .3f) { A.scroll += (A.target - A.scroll) * (1 - std::exp(-dt * 14)); A.dirty = true; } else A.scroll = A.target;
        static bool blink; if (bool b = A.writing && A.focus && caretOn(); b != blink) { blink = b; A.dirty = true; }
        bool on = GetTickCount64() < A.toastEnd; if (on != toastOn) { toastOn = on; A.dirty = true; }
        static ULONGLONG waved; bool moving = micOn() && !A.hidden; if (ULONGLONG now = GetTickCount64(); moving && now - waved >= 50) { waved = now; A.dirty = true; }      // the wave moves 20 times a second
        if (A.dirty || A.dotDirty) { bool dotOnly = !A.dirty; A.dirty = A.dotDirty = false; draw(dotOnly); } else if (!A.playing) MsgWaitForMultipleObjects(0, nullptr, FALSE, moving ? 25 : A.writing ? 50 : 200, QS_ALLINPUT);
    }
}
