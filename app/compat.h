// Runtime OS, DWM, DXGI adapter, display topology, capture-affinity, privilege, and window-mode checks.
#pragma once
#include <windows.h>
#include <dwmapi.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <algorithm>
#include <string>
#include <vector>

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif
#ifndef WDA_MONITOR
#define WDA_MONITOR 0x00000001
#endif
#ifndef WDA_NONE
#define WDA_NONE 0x00000000
#endif

namespace compat {

using Microsoft::WRL::ComPtr;

enum PresentationMode {
    MODE_OVERLAY_HUD = 0,      // Floating non-activating topmost HUD (default)
    MODE_STANDARD_WIN = 1,     // Focusable standard window (taskbar & Alt+Tab visible, user-toggled topmost)
    MODE_COMPACT_BAR = 2       // Compact camera-parked reading bar
};

inline const wchar_t* modeName(PresentationMode m) {
    switch (m) {
    case MODE_STANDARD_WIN: return L"Standard Window";
    case MODE_COMPACT_BAR: return L"Compact Bar";
    default: return L"Overlay HUD";
    }
}

inline bool isProcessElevated() {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return false;
    TOKEN_ELEVATION elev{};
    DWORD sz = sizeof(elev);
    bool elevated = GetTokenInformation(tok, TokenElevation, &elev, sz, &sz) && elev.TokenIsElevated != 0;
    CloseHandle(tok);
    return elevated;
}

struct OsBuildInfo {
    DWORD major = 0;
    DWORD minor = 0;
    DWORD build = 0;
    bool queried = false;
    bool supportsExcludeFromCapture() const { return queried && (major > 10 || (major == 10 && build >= 19041)); }
};

inline OsBuildInfo queryOsBuild() {
    OsBuildInfo info;
    struct RtlOsVersionInfoW {
        ULONG dwOSVersionInfoSize;
        ULONG dwMajorVersion;
        ULONG dwMinorVersion;
        ULONG dwBuildNumber;
        ULONG dwPlatformId;
        WCHAR szCSDVersion[128];
    };
    using RtlGetVersionFn = LONG(WINAPI*)(RtlOsVersionInfoW*);
    if (HMODULE ntdll = GetModuleHandleW(L"ntdll.dll")) {
        auto fn = (RtlGetVersionFn)(void*)GetProcAddress(ntdll, "RtlGetVersion");
        if (fn) {
            RtlOsVersionInfoW v{};
            v.dwOSVersionInfoSize = sizeof(v);
            if (fn(&v) == 0) {
                info.major = v.dwMajorVersion;
                info.minor = v.dwMinorVersion;
                info.build = v.dwBuildNumber;
                info.queried = true;
            }
        }
    }
    return info;
}

inline bool isDwmComposing() {
    using DwmIsCompFn = HRESULT(WINAPI*)(BOOL*);
    static DwmIsCompFn fn = []() -> DwmIsCompFn {
        HMODULE mod = LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return mod ? (DwmIsCompFn)(void*)GetProcAddress(mod, "DwmIsCompositionEnabled") : nullptr;
    }();
    if (!fn) return false;
    BOOL enabled = FALSE;
    return SUCCEEDED(fn(&enabled)) && enabled != FALSE;
}

struct DxgiAdapterSummary {
    std::wstring primaryDescription;
    UINT primaryVendorId = 0;
    UINT primaryDeviceId = 0;
    int adapterCount = 0;
    bool primaryIsSoftware = false;
    HRESULT enumHr = S_OK;
};

inline DxgiAdapterSummary inspectDxgiAdapters() {
    DxgiAdapterSummary sum;
    ComPtr<IDXGIFactory1> fac;
    sum.enumHr = CreateDXGIFactory1(IID_PPV_ARGS(&fac));
    if (FAILED(sum.enumHr) || !fac) return sum;
    for (UINT i = 0;; i++) {
        ComPtr<IDXGIAdapter1> ad;
        HRESULT hr = fac->EnumAdapters1(i, &ad);
        if (hr == DXGI_ERROR_NOT_FOUND) break;
        if (FAILED(hr) || !ad) break;
        DXGI_ADAPTER_DESC1 desc{};
        if (SUCCEEDED(ad->GetDesc1(&desc))) {
            if (sum.adapterCount == 0) {
                sum.primaryDescription = desc.Description;
                sum.primaryVendorId = desc.VendorId;
                sum.primaryDeviceId = desc.DeviceId;
                sum.primaryIsSoftware = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
            }
            sum.adapterCount++;
        }
    }
    return sum;
}

struct AffinityResult {
    bool osSupported = false;
    bool dwmComposing = false;
    bool setOk = false;
    bool verified = false;
    DWORD actual = 0;
    DWORD lastError = 0;
};

inline AffinityResult applyStrictCaptureExclusion(HWND h, bool testVisibleOverride) {
    AffinityResult r;
    OsBuildInfo os = queryOsBuild();
    r.osSupported = os.supportsExcludeFromCapture();
    r.dwmComposing = isDwmComposing();

    if (testVisibleOverride) {
        SetLastError(0);
        r.setOk = SetWindowDisplayAffinity(h, WDA_NONE) != FALSE;
        r.lastError = GetLastError();
        GetWindowDisplayAffinity(h, &r.actual);
        r.verified = false;
        return r;
    }

    if (!r.osSupported || !r.dwmComposing) {
        r.lastError = ERROR_NOT_SUPPORTED;
        GetWindowDisplayAffinity(h, &r.actual);
        return r;
    }

    SetLastError(0);
    r.setOk = SetWindowDisplayAffinity(h, WDA_EXCLUDEFROMCAPTURE) != FALSE;
    r.lastError = GetLastError();
    if (GetWindowDisplayAffinity(h, &r.actual)) {
        r.verified = (r.actual == WDA_EXCLUDEFROMCAPTURE);
    }
    return r;
}

struct MonitorEntry {
    RECT monitor{};
    RECT work{};
    bool primary = false;
};

struct DisplayTopology {
    std::vector<MonitorEntry> monitors;
    bool remoteSession = false;
    bool duplicated = false;
    LONG displayConfigStatus = ERROR_SUCCESS;
    UINT32 activePaths = 0;
};

inline DisplayTopology inspectDisplays(bool forceDuplicated = false) {
    DisplayTopology t;
    t.remoteSession = GetSystemMetrics(SM_REMOTESESSION) != 0;
    t.duplicated = forceDuplicated;

    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR hm, HDC, LPRECT, LPARAM lp) -> BOOL {
        auto* list = (std::vector<MonitorEntry>*)lp;
        MONITORINFO mi{sizeof(mi)};
        if (GetMonitorInfoW(hm, &mi)) {
            list->push_back({mi.rcMonitor, mi.rcWork, (mi.dwFlags & MONITORINFOF_PRIMARY) != 0});
        }
        return TRUE;
    }, (LPARAM)&t.monitors);

    UINT32 np = 0, nm = 0;
    LONG st = GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm);
    t.displayConfigStatus = st;
    if (st == ERROR_SUCCESS && np > 0) {
        static std::vector<DISPLAYCONFIG_PATH_INFO> p;
        static std::vector<DISPLAYCONFIG_MODE_INFO> m;
        p.resize(np);
        m.resize(nm);
        st = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, p.data(), &nm, m.data(), nullptr);
        t.displayConfigStatus = st;
        if (st == ERROR_SUCCESS) {
            t.activePaths = np;
            for (UINT32 i = 0; i < np; i++) {
                for (UINT32 j = i + 1; j < np; j++) {
                    const auto& a = p[i].sourceInfo;
                    const auto& b = p[j].sourceInfo;
                    if (a.id == b.id && a.adapterId.LowPart == b.adapterId.LowPart && a.adapterId.HighPart == b.adapterId.HighPart) {
                        t.duplicated = true;
                    }
                }
            }
        }
    }
    return t;
}

inline bool clampWindowToWorkArea(HWND h, int minW, int minH, bool& moved) {
    moved = false;
    RECT r{};
    if (!GetWindowRect(h, &r)) return false;
    HMONITOR hm = MonitorFromRect(&r, MONITOR_DEFAULTTONULL);
    if (!hm) {
        hm = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
        moved = true;
    }
    MONITORINFO mi{sizeof(mi)};
    if (!hm || !GetMonitorInfoW(hm, &mi)) return false;

    const RECT& wa = mi.rcWork;
    int ww = std::min<int>(std::max<int>(r.right - r.left, minW), wa.right - wa.left);
    int wh = std::min<int>(std::max<int>(r.bottom - r.top, minH), wa.bottom - wa.top);
    int nx = std::clamp<int>(r.left, wa.left, std::max<int>(wa.left, wa.right - ww));
    int ny = std::clamp<int>(r.top, wa.top, std::max<int>(wa.top, wa.bottom - wh));
    if (nx != r.left || ny != r.top || ww != (r.right - r.left) || wh != (r.bottom - r.top)) {
        moved = true;
        return SetWindowPos(h, nullptr, nx, ny, ww, wh, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
    }
    return true;
}

inline bool applyWindowStyles(HWND h, PresentationMode mode, bool writing, bool alwaysOnTop, bool clickThrough, bool& layeredFallback, DWORD& outErr) {
    layeredFallback = false;
    outErr = 0;

    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    ex &= ~(LONG_PTR)(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_APPWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT);

    // A normal window has what Windows needs to minimize, maximize and snap it. The frame itself is never drawn: WM_NCCALCSIZE gives it no room.
    const LONG_PTR frame = WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX, style = GetWindowLongPtrW(h, GWL_STYLE), want = mode == MODE_STANDARD_WIN ? style | frame : style & ~frame;
    if (want != style) {
        const DWORD plain = mode == MODE_STANDARD_WIN ? DWMNCRP_DISABLED : DWMNCRP_USEWINDOWSTYLE, corners = 1;      // no shadow or corners of Windows' own around the glass
        DwmSetWindowAttribute(h, DWMWA_NCRENDERING_POLICY, &plain, sizeof plain); DwmSetWindowAttribute(h, 33, &corners, sizeof corners);
        SetWindowLongPtrW(h, GWL_STYLE, want);
    }

    if (mode == MODE_STANDARD_WIN) {
        ex |= WS_EX_APPWINDOW;
        if (alwaysOnTop) ex |= WS_EX_TOPMOST;
    } else {
        ex |= WS_EX_TOOLWINDOW;
        if (!writing) ex |= WS_EX_NOACTIVATE;
        if (alwaysOnTop) ex |= WS_EX_TOPMOST;
    }

    if (clickThrough) {
        SetLastError(0);
        SetWindowLongPtrW(h, GWL_EXSTYLE, ex | WS_EX_LAYERED | WS_EX_TRANSPARENT);
        if (!SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA)) {
            outErr = GetLastError();
            layeredFallback = true;
            SetWindowLongPtrW(h, GWL_EXSTYLE, ex | WS_EX_TRANSPARENT);
        }
    } else {
        SetWindowLongPtrW(h, GWL_EXSTYLE, ex);
    }

    HWND insertAfter = alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
    SetWindowPos(h, insertAfter, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    return !layeredFallback;
}

} // namespace compat
