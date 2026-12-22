// Frosted glass: Windows itself blurs what is behind the window. The blur is made by the desktop compositor and is only ever on the
// screen; this app gets no picture of what is behind it. Needs Windows 11, and "Transparency effects" switched on. Without them the
// window is the same, only clear instead of frosted.
#pragma once
#include <windows.h>
#ifdef _MSC_VER
#include <DispatcherQueue.h>
#include <dwmapi.h>
#include <roapi.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>
#include <windows.system.h>
#include <windows.ui.composition.h>
#include <windows.ui.composition.desktop.h>
#include <windows.ui.composition.interop.h>
#pragma comment(lib, "runtimeobject")
#pragma comment(lib, "dwmapi")
#pragma comment(lib, "coremessaging")
#endif

namespace glass {
inline HRESULT error = S_FALSE;      // S_OK once the blur is there
inline bool allowed(bool software) {      // the switch in Settings, Personalisation, Colours; not on battery saver, and not without a graphics card, where Windows shows black instead
    if (DWORD f = 0, n = sizeof f; software && (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\Dwm", L"ForceEffectMode", RRF_RT_REG_DWORD, nullptr, &f, &n) || f != 2)) return false;
    if (SYSTEM_POWER_STATUS p{}; GetSystemPowerStatus(&p) && p.SystemStatusFlag == 1) return false;
    DWORD v = 1, n = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RRF_RT_REG_DWORD, nullptr, &v, &n);
    HIGHCONTRASTW hc{sizeof hc}; SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0); return v != 0 && !(hc.dwFlags & HCF_HIGHCONTRASTON);
}
#ifdef _MSC_VER
namespace comp = ABI::Windows::UI::Composition;
template <class T> using Ptr = Microsoft::WRL::ComPtr<T>;
struct Parts {
    Ptr<ABI::Windows::System::IDispatcherQueueController> queue; Ptr<comp::ICompositor> compositor; Ptr<comp::Desktop::IDesktopWindowTarget> target;
    Ptr<comp::IVisual> pane; Ptr<comp::ICompositionRoundedRectangleGeometry> edge; float w = 0, h = 0, opacity = 0;
};
inline Parts& parts = *new Parts;      // never freed: Windows takes it apart with the process, and the order at exit does not matter then
inline HRESULT build(HWND h) {
    HRESULT hr; auto bad = [&](HRESULT r) { hr = r; return FAILED(r); };
    BOOL yes = TRUE; if (bad(DwmSetWindowAttribute(h, 17 /* DWMWA_USE_HOSTBACKDROPBRUSH */, &yes, sizeof yes))) return hr;
    DispatcherQueueOptions o{sizeof o, DQTYPE_THREAD_CURRENT, DQTAT_COM_NONE}; if (!parts.queue && bad(CreateDispatcherQueueController(o, &parts.queue))) return hr;
    hr = RoInitialize(RO_INIT_SINGLETHREADED); if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return hr;
    Ptr<IInspectable> made; if (bad(RoActivateInstance(Microsoft::WRL::Wrappers::HStringReference(RuntimeClass_Windows_UI_Composition_Compositor).Get(), &made)) || bad(made.As(&parts.compositor))) return hr;
    Ptr<comp::Desktop::ICompositorDesktopInterop> desk; Ptr<comp::ICompositor3> c3; Ptr<comp::ICompositor5> c5; Ptr<comp::ICompositor6> c6; if (bad(made.As(&desk)) || bad(made.As(&c3)) || bad(made.As(&c5)) || bad(made.As(&c6))) return hr;
    if (bad(desk->CreateDesktopWindowTarget(h, FALSE, &parts.target))) return hr;      // FALSE: beneath the app's own picture
    Ptr<comp::ISpriteVisual> sprite; Ptr<comp::ICompositionBackdropBrush> blur; Ptr<comp::ICompositionBrush> brush; Ptr<comp::IVisual> pane; Ptr<comp::ICompositionGeometry> geometry; Ptr<comp::ICompositionGeometricClip> cut; Ptr<comp::ICompositionClip> clip; Ptr<comp::ICompositionTarget> root;
    if (bad(parts.compositor->CreateSpriteVisual(&sprite)) || bad(c3->CreateHostBackdropBrush(&blur)) || bad(blur.As(&brush)) || bad(sprite->put_Brush(brush.Get())) || bad(sprite.As(&pane))) return hr;
    if (bad(c5->CreateRoundedRectangleGeometry(&parts.edge)) || bad(parts.edge.As(&geometry)) || bad(c6->CreateGeometricClipWithGeometry(geometry.Get(), &cut)) || bad(cut.As(&clip)) || bad(pane->put_Clip(clip.Get())) || bad(pane->put_Opacity(0))) return hr;
    if (bad(parts.target.As(&root)) || bad(root->put_Root(pane.Get()))) return hr; parts.pane = pane; return S_OK;
}
inline void start(HWND h, DWORD version) { if (version >= 22000 && !parts.pane) error = build(h); }
inline void fit(float w, float h, float radius, float opacity) {      // in pixels
    if (!parts.pane) return;
    if (w != parts.w || h != parts.h) { parts.w = w; parts.h = h; parts.pane->put_Size({w, h}); parts.edge->put_Size({w, h}); parts.edge->put_CornerRadius({radius, radius}); }
    if (opacity != parts.opacity) { parts.opacity = opacity; parts.pane->put_Opacity(opacity); }
}
#else
inline void start(HWND, DWORD) {}
inline void fit(float, float, float, float) {}
#endif
}
