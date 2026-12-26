// files.h: choosing a file, opening it in its own app, counting its pages, pictures of PDF pages.
// Header only. No function here lets an exception out. Nothing here changes the chosen file.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <propsys.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <atomic>
#include <initializer_list>
#include <string>
#include <vector>

namespace files {
using Microsoft::WRL::ComPtr;

template <class F> F proc(const wchar_t* dll, const char* name) {
    HMODULE m = LoadLibraryExW(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return m ? reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name))) : nullptr;
}
struct Com {   // COM for the length of one function
    HRESULT hr; explicit Com(DWORD how) : hr(CoInitializeEx(nullptr, how)) {}
    ~Com() { if (SUCCEEDED(hr)) CoUninitialize(); }
    Com(const Com&) = delete; Com& operator=(const Com&) = delete;
};

// ---- 1. Windows' own file window, kept out of captures while the app is Hidden ----
struct Picked { std::wstring path; bool cancelled = false, failed = false; };

namespace guard {
inline SRWLOCK lock = SRWLOCK_INIT;                 // for active, hiddenNow and on together
inline bool active = false, hiddenNow = false;
inline std::atomic<bool> on{false}, escaped{false};   // on: a file window is open and the app is Hidden
struct Lock { Lock() { AcquireSRWLockExclusive(&lock); } ~Lock() { ReleaseSRWLockExclusive(&lock); } Lock(const Lock&) = delete; Lock& operator=(const Lock&) = delete; };
inline std::atomic<DWORD> dialogThread{0}, ownerThread{0};
constexpr DWORD OUT_OF_CAPTURE = 0x11;   // WDA_EXCLUDEFROMCAPTURE
constexpr wchar_t MARK[] = L"files.covered";   // on the windows that were covered here, so that no others are uncovered

inline bool ours(HWND h) {   // a top-level window of this process that is not one of the app's own
    if (!h || ((GetWindowLongPtrW(h, GWL_STYLE) & WS_CHILD) && GetAncestor(h, GA_PARENT) != GetDesktopWindow())) return false;   // the list of a drop-down is a child of the desktop
    DWORD pid = 0, tid = GetWindowThreadProcessId(h, &pid);
    return pid == GetCurrentProcessId() && tid != ownerThread;
}
inline bool covered(HWND h) { DWORD a = 0; return GetWindowDisplayAffinity(h, &a) && a == OUT_OF_CAPTURE; }
inline BOOL CALLBACK closeDialog(HWND h, LPARAM) {
    wchar_t c[16]{}; GetClassNameW(h, c, 16);
    if (!lstrcmpW(c, L"#32770")) PostMessageW(h, WM_CLOSE, 0, 0);
    return TRUE;
}
inline void refuse(HWND h) {   // it can't be kept out of captures, so nobody gets to see it
    escaped = true;
    SetWindowLongPtrW(h, GWL_EXSTYLE, GetWindowLongPtrW(h, GWL_EXSTYLE) | WS_EX_LAYERED);
    SetLayeredWindowAttributes(h, 0, 0, LWA_ALPHA);
    ShowWindowAsync(h, SW_HIDE);
    if (DWORD t = dialogThread) EnumThreadWindows(t, closeDialog, 0);
}
inline bool hide(HWND h) {
    if (covered(h)) return true;
    if (!SetWindowDisplayAffinity(h, OUT_OF_CAPTURE)) return false;
    SetPropW(h, MARK, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(1))); return true;
}
inline void check(HWND h, bool showing) {
    if (on && ours(h) && !hide(h) && showing) refuse(h);   // some helper windows (IME) refuse, but are never shown
}
// First net: every message sent to a window of the dialog's thread, before the window gets it.
inline LRESULT CALLBACK sent(int code, WPARAM w, LPARAM l) {
    if (code >= 0 && on) {
        auto m = reinterpret_cast<const CWPSTRUCT*>(l);
        if (m->message == WM_NCCREATE) check(m->hwnd, false);
        else if (m->message == WM_SHOWWINDOW && m->wParam) check(m->hwnd, true);
        else if (m->message == WM_WINDOWPOSCHANGING && m->lParam && (reinterpret_cast<const WINDOWPOS*>(m->lParam)->flags & SWP_SHOWWINDOW)) check(m->hwnd, true);
    }
    return CallNextHookEx(nullptr, code, w, l);
}
// Second net: windows that other threads of this process make, for example shell extensions.
inline void CALLBACK event(HWINEVENTHOOK, DWORD e, HWND h, LONG object, LONG child, DWORD, DWORD) {
    if (object == OBJID_WINDOW && child == CHILDID_SELF) check(h, e == EVENT_OBJECT_SHOW);
}
struct Left { HWND h[32]; int n = 0; bool hide = false; };
inline BOOL CALLBACK each(HWND h, LPARAM l) {
    auto left = reinterpret_cast<Left*>(l);
    if (!ours(h)) return TRUE;
    if (left->hide) { if (!hide(h) && IsWindowVisible(h) && left->n < 32) left->h[left->n++] = h; }
    else if (GetPropW(h, MARK)) { RemovePropW(h, MARK); SetWindowDisplayAffinity(h, 0); }
    return TRUE;
}
}  // namespace guard

// Call this at EVERY change between Hidden and Normal, also without a file window: BEFORE the app goes Hidden, AFTER it is Normal.
inline void cover(bool hidden) {
    guard::Left left; left.hide = hidden;
    {
        guard::Lock l; guard::hiddenNow = hidden;
        if (!guard::active) return;
        guard::on = hidden; EnumWindows(guard::each, reinterpret_cast<LPARAM>(&left));
    }
    for (int i = 0; i < left.n; i++) guard::refuse(left.h[i]);   // outside the lock: this can wait for the other thread
}

// Blocks until the person has chosen. Call it on a thread of its own, never on the window's thread. It needs the app's window as owner.
inline Picked choose(HWND owner, bool hidden) {
    Picked r; r.failed = true;
    if (!owner || GetWindowThreadProcessId(owner, nullptr) == GetCurrentThreadId()) return r;
    struct Off { HHOOK a = nullptr; HWINEVENTHOOK b = nullptr; bool mine = false; ~Off() {
        if (a) UnhookWindowsHookEx(a);
        if (b) UnhookWinEvent(b);
        if (mine) { guard::Lock l; guard::on = false; guard::dialogThread = 0; guard::active = false; } } };
    try {
        Com com(COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        if (FAILED(com.hr)) return r;
        Off off;
        {
            guard::Lock l;
            if (guard::active) return r;   // one file window at a time
            guard::active = off.mine = true; guard::escaped = false; guard::dialogThread = GetCurrentThreadId();
            guard::ownerThread = GetWindowThreadProcessId(owner, nullptr); guard::on = hidden || guard::hiddenNow;
        }
        off.a = SetWindowsHookExW(WH_CALLWNDPROC, guard::sent, nullptr, GetCurrentThreadId());
        off.b = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_SHOW, GetModuleHandleW(nullptr), guard::event, GetCurrentProcessId(), 0, WINEVENT_INCONTEXT);
        if (!off.a || !off.b) return r;
        ComPtr<IFileOpenDialog> d; DWORD o = 0;
        if (FAILED(CoCreateInstance(__uuidof(FileOpenDialog), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IFileOpenDialog), reinterpret_cast<void**>(d.GetAddressOf())))) return r;
        const COMDLG_FILTERSPEC kinds[] = {{L"All files", L"*.*"},
            {L"Presentations, documents and PDFs", L"*.pptx;*.ppt;*.pptm;*.ppsx;*.pps;*.odp;*.key;*.docx;*.doc;*.docm;*.odt;*.rtf;*.pdf;*.txt;*.md"}};
        if (FAILED(d->GetOptions(&o)) || FAILED(d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_NOCHANGEDIR | FOS_DONTADDTORECENT))) return r;
        d->SetFileTypes(2, kinds); d->SetFileTypeIndex(1); d->SetTitle(L"Choose the file you will show");
        const HRESULT shown = d->Show(owner);
        if (guard::escaped) return r;
        if (shown == HRESULT_FROM_WIN32(ERROR_CANCELLED)) { r.failed = false; r.cancelled = true; return r; }
        ComPtr<IShellItem> item; PWSTR p = nullptr;
        if (FAILED(shown) || FAILED(d->GetResult(&item)) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) || !p) return r;
        struct Free { PWSTR p; ~Free() { CoTaskMemFree(p); } } release{p};
        r.path = p; r.failed = r.path.empty();
    } catch (...) { r = Picked{}; r.failed = true; }
    return r;
}

// ---- 2. Pages or slides, as Windows knows them. 0 = unknown. The number is the one saved in the file and can be old. ----
inline int count(const std::wstring& path, bool slides) {
    Com com(COINIT_APARTMENTTHREADED);
    if (FAILED(com.hr) && com.hr != RPC_E_CHANGED_MODE) return 0;
    const PROPERTYKEY pages = {{0xf29f85e0, 0x4ff9, 0x1068, {0xab, 0x91, 0x08, 0x00, 0x2b, 0x27, 0xb3, 0xd9}}, 14};
    const PROPERTYKEY shown = {{0xd5cdd502, 0x2e9c, 0x101b, {0x93, 0x97, 0x08, 0x00, 0x2b, 0x2c, 0xf9, 0xae}}, 7};
    ComPtr<IPropertyStore> s; PROPVARIANT v; PropVariantInit(&v); long n = 0;
    if (SUCCEEDED(SHGetPropertyStoreFromParsingName(path.c_str(), nullptr, GPS_DEFAULT, __uuidof(IPropertyStore), reinterpret_cast<void**>(s.GetAddressOf()))) &&
        SUCCEEDED(s->GetValue(slides ? shown : pages, &v)))
        n = v.vt == VT_I4 ? v.lVal : v.vt == VT_UI4 && v.ulVal < 100000 ? static_cast<long>(v.ulVal) : 0;
    PropVariantClear(&v);
    return n > 0 && n < 100000 ? static_cast<int>(n) : 0;
}

// ---- 3. PDF through Windows.Data.Pdf ----
// IIDs and the order of the methods were read from C:\Windows\System32\WinMetadata\Windows.Data.winmd and
// Windows.Foundation.winmd on Windows 11 build 26300. Slots 0-2 IUnknown, 3-5 IInspectable, then as listed.
namespace winrt {
constexpr GUID IID_Statics = {0x433a0b5f, 0xc007, 0x4788, {0x90, 0xf2, 0x08, 0x14, 0x3d, 0x92, 0x25, 0x99}};
constexpr GUID IID_Stream = {0x905a0fe1, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
constexpr GUID IID_AsyncInfo = {0x00000036, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
constexpr GUID IID_Options = {0x3c98056f, 0xb7cf, 0x4c29, {0x9a, 0x04, 0x52, 0xd9, 0x02, 0x67, 0xf4, 0x25}};
struct Size { float w, h; };
struct Rect { float x, y, w, h; };
struct Inspectable : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetIids(ULONG*, IID**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetRuntimeClassName(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetTrustLevel(int*) = 0;
};
struct AsyncInfo : Inspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Status(int*) = 0;   // 0 started, 1 completed, 2 cancelled, 3 error
    virtual HRESULT STDMETHODCALLTYPE get_ErrorCode(HRESULT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Cancel() = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
};
struct Action : Inspectable {
    virtual HRESULT STDMETHODCALLTYPE put_Completed(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults() = 0;
};
struct Options : Inspectable {
    virtual HRESULT STDMETHODCALLTYPE get_SourceRect(Rect*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_SourceRect(Rect) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DestinationWidth(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_DestinationWidth(UINT32) = 0;   // later methods are not used
};
struct Page : Inspectable {
    virtual HRESULT STDMETHODCALLTYPE RenderToStreamAsync(IUnknown*, Action**) = 0;
    virtual HRESULT STDMETHODCALLTYPE RenderWithOptionsToStreamAsync(IUnknown*, Options*, Action**) = 0;
    virtual HRESULT STDMETHODCALLTYPE PreparePageAsync(Action**) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Index(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(Size*) = 0;   // later methods are not used
};
struct Document : Inspectable {
    virtual HRESULT STDMETHODCALLTYPE GetPage(UINT32, Page**) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PageCount(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsPasswordProtected(unsigned char*) = 0;
};
struct Loading : Inspectable {   // IAsyncOperation<PdfDocument>
    virtual HRESULT STDMETHODCALLTYPE put_Completed(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(Document**) = 0;
};
struct Statics : Inspectable {
    virtual HRESULT STDMETHODCALLTYPE LoadFromFileAsync(IUnknown*, Loading**) = 0;
    virtual HRESULT STDMETHODCALLTYPE LoadFromFileWithPasswordAsync(IUnknown*, void*, Loading**) = 0;
    virtual HRESULT STDMETHODCALLTYPE LoadFromStreamAsync(IUnknown*, Loading**) = 0;   // the last one is not used
};
struct Name {   // an HSTRING
    void* s = nullptr;
    explicit Name(const wchar_t* t) { if (auto f = proc<HRESULT(WINAPI*)(PCWSTR, UINT32, void**)>(L"combase.dll", "WindowsCreateString")) if (FAILED(f(t, static_cast<UINT32>(lstrlenW(t)), &s))) s = nullptr; }
    ~Name() { if (s) if (auto f = proc<HRESULT(WINAPI*)(void*)>(L"combase.dll", "WindowsDeleteString")) f(s); }
    Name(const Name&) = delete; Name& operator=(const Name&) = delete;
};
inline bool wait(IUnknown* work, ULONGLONG limit = 15000) {
    ComPtr<AsyncInfo> i; int s = 0;
    if (!work || FAILED(work->QueryInterface(IID_AsyncInfo, reinterpret_cast<void**>(i.GetAddressOf())))) return false;
    for (const ULONGLONG end = GetTickCount64() + limit;; Sleep(5)) {
        if (FAILED(i->get_Status(&s))) return false;
        if (s) return s == 1;
        if (GetTickCount64() > end) {
            i->Cancel();
            for (int k = 0; k < 200 && SUCCEEDED(i->get_Status(&s)) && !s; k++) Sleep(10);
            if (s) i->Close();
            return false;
        }
    }
}
inline bool wrap(IStream* s, ComPtr<IUnknown>& out) {
    auto f = proc<HRESULT(WINAPI*)(IStream*, int, REFIID, void**)>(L"shcore.dll", "CreateRandomAccessStreamOverStream");
    return f && SUCCEEDED(f(s, 0, IID_Stream, reinterpret_cast<void**>(out.ReleaseAndGetAddressOf())));
}
}  // namespace winrt

// Use one Pdf on one worker thread only, after CoInitializeEx(nullptr, COINIT_MULTITHREADED), and let it go before CoUninitialize.
class Pdf {
    ComPtr<winrt::Document> doc; int n = 0; double scale = 1;   // Windows multiplies the asked width by the screen's scaling
public:
    // The file is copied to memory, so the person can go on editing and saving it.
    bool open(const std::wstring& path) {
        doc.Reset(); n = 0; scale = 1;
        try {
            struct File { HANDLE h; ~File() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); } }
                f{CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr)};
            LARGE_INTEGER size{};
            if (f.h == INVALID_HANDLE_VALUE || !GetFileSizeEx(f.h, &size) || size.QuadPart < 8 || size.QuadPart > (256LL << 20)) return false;
            ComPtr<IStream> mem; mem.Attach(SHCreateMemStream(nullptr, 0));
            if (!mem) return false;
            std::vector<BYTE> part(1 << 20); LONGLONG total = 0;
            for (;;) {
                DWORD got = 0; ULONG put = 0;
                if (!ReadFile(f.h, part.data(), static_cast<DWORD>(part.size()), &got, nullptr)) return false;
                if (!got) break;
                if ((total += got) > (256LL << 20) || FAILED(mem->Write(part.data(), got, &put)) || put != got) return false;
            }
            const LARGE_INTEGER start{};
            if (FAILED(mem->Seek(start, STREAM_SEEK_SET, nullptr))) return false;
            auto get = proc<HRESULT(WINAPI*)(void*, REFIID, void**)>(L"combase.dll", "RoGetActivationFactory");
            winrt::Name name(L"Windows.Data.Pdf.PdfDocument");
            ComPtr<winrt::Statics> st; ComPtr<IUnknown> in; ComPtr<winrt::Loading> load; ComPtr<winrt::Document> d; UINT32 c = 0; unsigned char locked = 1;
            if (!get || !name.s || FAILED(get(name.s, winrt::IID_Statics, reinterpret_cast<void**>(st.GetAddressOf()))) || !winrt::wrap(mem.Get(), in) ||
                FAILED(st->LoadFromStreamAsync(in.Get(), &load)) || !winrt::wait(load.Get()) || FAILED(load->GetResults(&d)) || !d ||
                FAILED(d->get_IsPasswordProtected(&locked)) || locked || FAILED(d->get_PageCount(&c)) || !c || c > 100000) return false;
            doc = d; n = static_cast<int>(c); return true;
        } catch (...) { return false; }
    }
    int pages() const { return n; }
    // The picture is at most maxWidth wide (16 to 8192). The first one may be drawn twice, to learn the scaling.
    bool picture(int page, UINT maxWidth, std::vector<BYTE>& bgraPremultiplied, UINT& w, UINT& h) {
        const double before = scale;
        for (int i = 0; i < 3; i++) {
            double aim = 0;
            if (!draw(page, maxWidth, bgraPremultiplied, w, h, aim)) break;
            if (w <= maxWidth && (w >= aim * 0.8 || aim < 16 || i == 2)) return true;
            scale *= w / aim * (i ? 1.01 : 1);
        }
        scale = before; bgraPremultiplied.clear(); w = h = 0; return false;
    }
private:
    bool draw(int page, UINT maxWidth, std::vector<BYTE>& bgraPremultiplied, UINT& w, UINT& h, double& wide) {
        w = h = 0;
        try {
            bgraPremultiplied.clear();
            if (!doc || page < 1 || page > n || maxWidth < 16 || maxWidth > 8192) return false;
            ComPtr<winrt::Page> p; winrt::Size size{};
            if (FAILED(doc->GetPage(static_cast<UINT32>(page - 1), &p)) || !p || FAILED(p->get_Size(&size)) || !(size.w > 0) || !(size.h > 0)) return false;
            // A page may be a very long strip: never more than four times as high as maxWidth.
            wide = maxWidth;
            if (wide * size.h / size.w > 4.0 * maxWidth) wide = 4.0 * maxWidth * size.w / size.h;
            if (wide < 1) wide = 1;
            auto make = proc<HRESULT(WINAPI*)(void*, void**)>(L"combase.dll", "RoActivateInstance");
            winrt::Name name(L"Windows.Data.Pdf.PdfPageRenderOptions");
            ComPtr<IUnknown> raw, out; ComPtr<winrt::Options> opt; ComPtr<winrt::Action> work;
            ComPtr<IStream> mem; mem.Attach(SHCreateMemStream(nullptr, 0)); const LARGE_INTEGER start{};
            if (!mem || !make || !name.s || FAILED(make(name.s, reinterpret_cast<void**>(raw.GetAddressOf()))) ||
                FAILED(raw->QueryInterface(winrt::IID_Options, reinterpret_cast<void**>(opt.GetAddressOf()))) ||
                FAILED(opt->put_DestinationWidth(wide / scale < 1 ? 1 : static_cast<UINT32>(wide / scale))) || !winrt::wrap(mem.Get(), out) ||
                FAILED(p->RenderWithOptionsToStreamAsync(out.Get(), opt.Get(), &work)) || !winrt::wait(work.Get()) || FAILED(work->GetResults()) ||
                FAILED(mem->Seek(start, STREAM_SEEK_SET, nullptr))) return false;
            ComPtr<IWICImagingFactory> wic; ComPtr<IWICBitmapDecoder> dec; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICFormatConverter> conv; UINT pw = 0, ph = 0;
            const GUID factory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};   // CLSID_WICImagingFactory1
            const GUID pbgra = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10}};     // GUID_WICPixelFormat32bppPBGRA
            if (FAILED(CoCreateInstance(factory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), reinterpret_cast<void**>(wic.GetAddressOf()))) ||
                FAILED(wic->CreateDecoderFromStream(mem.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &dec)) || FAILED(dec->GetFrame(0, &frame)) ||
                FAILED(wic->CreateFormatConverter(&conv)) || FAILED(conv->Initialize(frame.Get(), pbgra, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) ||
                FAILED(conv->GetSize(&pw, &ph)) || !pw || !ph || pw > 16384 || ph > 32768 || static_cast<ULONGLONG>(pw) * ph > (64ULL << 20)) return false;
            bgraPremultiplied.resize(static_cast<size_t>(pw) * ph * 4);
            if (FAILED(conv->CopyPixels(nullptr, pw * 4, static_cast<UINT>(bgraPremultiplied.size()), bgraPremultiplied.data()))) { bgraPremultiplied.clear(); return false; }
            w = pw; h = ph; return true;
        } catch (...) { bgraPremultiplied.clear(); return false; }
    }
};

// ---- 4. Open the file in its default app ----
// The full path if the file may be opened, else empty. Refused: programs and scripts, what Windows calls dangerous,
// types whose default app runs them (python, java ...), folders, names without a type, hidden streams (a.txt:b.exe).
inline std::wstring harmless(const std::wstring& path) {
    try {
        wchar_t full[2048]; const DWORD n = GetFullPathNameW(path.c_str(), 2048, full, nullptr);   // also takes away dots and spaces at the end
        if (path.empty() || !n || n >= 2048) return {};
        const std::wstring p(full, n);
        if (p.find(L':', p.rfind(L"\\\\?\\", 0) == 0 ? 6 : 2) != std::wstring::npos) return {};
        const DWORD a = GetFileAttributesW(full);
        if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) return {};
        std::wstring e = PathFindExtensionW(full);
        if (e.size() < 2 || e[1] == L'{' || AssocIsDangerous(e.c_str())) return {};
        CharLowerBuffW(&e[0], static_cast<DWORD>(e.size()));
        const std::wstring list = L".exe.com.bat.cmd.msi.msp.msix.msixbundle.appx.appxbundle.appinstaller.application.appref-ms.xbap.ps1.ps2.psm1.psd1.ps1xml.psc1.psc2.msh.msh1.msh2.vbs.vbe.js.jse.mjs.cjs.wsf.wsh.wsc.sct.hta.lnk.url.website.scr.pif.reg.msc.cpl.inf.jar.jnlp.py.pyw.pyz.pyzw.pyc.rb.pl.php.lua.sh.bash.zsh.csh.nsh.ahk.au3.diagcab.diagcfg.diagpkg.search-ms.searchconnector-ms.library-ms.settingcontent-ms.theme.themepack.deskthemepack.rdp.chm.hlp.iso.img.vhd.vhdx.wim.ppa.ppam.xll.xla.xlam.wll.gadget.scf.job.dll.sys.ocx.drv.";
        if (list.find(e + L".") != std::wstring::npos) return {};
        wchar_t run[4096]; const DWORD k = GetEnvironmentVariableW(L"PATHEXT", run, 4096);   // what this PC runs as a program
        if (k && k < 4096) { CharLowerBuffW(run, k); if ((L";" + std::wstring(run, k) + L";").find(L";" + e + L";") != std::wstring::npos) return {}; }
        wchar_t app[1024]; DWORD c = 1024;
        if (SUCCEEDED(AssocQueryStringW(ASSOCF_NONE, ASSOCSTR_EXECUTABLE, e.c_str(), nullptr, app, &c))) {
            std::wstring x = PathFindFileNameW(app); if (!x.empty()) CharLowerBuffW(&x[0], static_cast<DWORD>(x.size()));
            if (x == L"%1") return {};
            for (const wchar_t* bad : {L"py.exe", L"pyw.exe", L"python", L"node.exe", L"wscript", L"cscript", L"powershell.exe", L"pwsh", L"cmd.exe", L"mshta", L"java", L"perl", L"ruby", L"php", L"bash", L"wsl", L"rundll32", L"regedit", L"msiexec", L"autohotkey", L"lua", L"mmc.exe"})
                if (x.rfind(bad, 0) == 0) return {};
        }
        return p;
    } catch (...) { return {}; }
}
// Blocks for a moment. Call it on a worker thread that has no COM yet. The app that opens is visible in captures, and so is Windows' "Open with".
inline bool open(const std::wstring& path) {
    const std::wstring p = harmless(path);
    if (p.empty()) return false;
    Com com(COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFOW e{}; e.cbSize = sizeof e; e.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI; e.lpFile = p.c_str(); e.nShow = SW_SHOWNORMAL;
    if (ShellExecuteExW(&e)) return true;
    if (GetLastError() != ERROR_NO_ASSOCIATION) return false;
    SHELLEXECUTEINFOW ask{}; ask.cbSize = sizeof ask; ask.fMask = SEE_MASK_NOASYNC; ask.lpVerb = L"openas"; ask.lpFile = p.c_str(); ask.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&ask) != FALSE;
}
}  // namespace files
