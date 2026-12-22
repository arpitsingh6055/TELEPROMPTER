// Frosted glass: Windows itself blurs what is behind the window. The blur is made by the desktop compositor and is only ever on the
// screen; this app gets no picture of what is behind it. Needs Windows 11, and "Transparency effects" switched on. Without them the
// window is the same, only clear instead of frosted.
#pragma once
#include <windows.h>
#ifdef _MSC_VER
#include <unknwn.h>
#include <DispatcherQueue.h>
#include <dwmapi.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <windows.ui.composition.interop.h>
#pragma comment(lib, "windowsapp")
#pragma comment(lib, "dwmapi")
#pragma comment(lib, "coremessaging")
#endif

namespace glass {
inline HRESULT error = S_FALSE;      // S_OK once the blur is there
inline bool allowed() {      // the switch in Settings, Personalisation, Colours
    DWORD v = 1, n = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RRF_RT_REG_DWORD, nullptr, &v, &n);
    HIGHCONTRASTW hc{sizeof hc}; SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0); return v != 0 && !(hc.dwFlags & HCF_HIGHCONTRASTON);
}
#ifdef _MSC_VER
namespace wuc = winrt::Windows::UI::Composition;
struct Parts {
    winrt::Windows::System::DispatcherQueueController queue{nullptr}; wuc::Compositor compositor{nullptr}; wuc::Desktop::DesktopWindowTarget target{nullptr};
    wuc::SpriteVisual pane{nullptr}; wuc::CompositionRoundedRectangleGeometry edge{nullptr}; float w = 0, h = 0, opacity = 0;
};
inline Parts& parts = *new Parts;      // never freed: Windows takes it apart with the process, and the order at exit does not matter then
inline void start(HWND h, DWORD build) {
    if (build < 22000 || parts.pane) return;
    try {
        BOOL yes = TRUE; winrt::check_hresult(DwmSetWindowAttribute(h, 17 /* DWMWA_USE_HOSTBACKDROPBRUSH */, &yes, sizeof yes));
        if (!winrt::Windows::System::DispatcherQueue::GetForCurrentThread()) {
            DispatcherQueueOptions o{sizeof o, DQTYPE_THREAD_CURRENT, DQTAT_COM_NONE};
            winrt::check_hresult(CreateDispatcherQueueController(o, reinterpret_cast<ABI::Windows::System::IDispatcherQueueController**>(winrt::put_abi(parts.queue))));
        }
        parts.compositor = wuc::Compositor();
        auto desk = parts.compositor.as<ABI::Windows::UI::Composition::Desktop::ICompositorDesktopInterop>();
        winrt::check_hresult(desk->CreateDesktopWindowTarget(h, FALSE, reinterpret_cast<ABI::Windows::UI::Composition::Desktop::IDesktopWindowTarget**>(winrt::put_abi(parts.target))));      // FALSE: beneath the app's own picture
        auto pane = parts.compositor.CreateSpriteVisual(); pane.Brush(parts.compositor.CreateHostBackdropBrush());
        parts.edge = parts.compositor.CreateRoundedRectangleGeometry(); pane.Clip(parts.compositor.CreateGeometricClip(parts.edge)); pane.Opacity(0);
        parts.target.Root(pane); parts.pane = pane; error = S_OK;
    } catch (const winrt::hresult_error& e) { error = e.code(); parts.pane = nullptr; }
}
inline void fit(float w, float h, float radius, float opacity) {      // in pixels
    if (!parts.pane) return;
    try {
        if (w != parts.w || h != parts.h) { parts.w = w; parts.h = h; parts.pane.Size({w, h}); parts.edge.Size({w, h}); parts.edge.CornerRadius({radius, radius}); }
        if (opacity != parts.opacity) { parts.opacity = opacity; parts.pane.Opacity(opacity); }
    } catch (const winrt::hresult_error& e) { error = e.code(); parts.pane = nullptr; }
}
#else
inline void start(HWND, DWORD) {}
inline void fit(float, float, float, float) {}
#endif
}
