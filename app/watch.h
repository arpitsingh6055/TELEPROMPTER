// While the window is open to everybody, this looks out for the moments in which it should not be: a call, a recording, a full-screen
// show, a locked PC. Windows has no way to ask "is my screen being shared", so these are signs and not proof. That is why the
// window starts hidden every time, and why these signs only ever hide it and never show it.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <tlhelp32.h>
#include <set>
#include <string>
#include <vector>

namespace watch {
enum Sign : unsigned { CALL = 1, CAPTURE = 2, RECORDER = 4, SHOW = 8, AWAY = 16, SCREEN = 32 };

inline constexpr const wchar_t* STORE = L"Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore";
inline constexpr ULONGLONG SLACK = 10ULL * 60 * 10000000;      // 10 minutes in FILETIME units

// Windows keeps, for its privacy page, when each program last used the microphone and the camera. While one is in use its stop time is 0.
inline bool inUse(HKEY k, ULONGLONG& from) {
    ULONGLONG to = 1; DWORD n = sizeof from; if (RegGetValueW(k, nullptr, L"LastUsedTimeStart", RRF_RT_REG_QWORD, nullptr, &from, &n)) return false;
    n = sizeof to; if (RegGetValueW(k, nullptr, L"LastUsedTimeStop", RRF_RT_REG_QWORD, nullptr, &to, &n)) return false;
    return !to;
}
struct Seen { unsigned signs = 0; std::set<std::wstring> who; void add(Sign s, const std::wstring& name) { signs |= s; who.insert(std::to_wstring((unsigned)s) + L" " + name); } };      // who: each sign with the program behind it, so that a second call is not taken for the first
inline unsigned signOf(const std::wstring& w) { return (unsigned)_wtoi(w.c_str()); }
struct Proc { DWORD pid; std::wstring exe; };
inline bool snapshot(std::vector<Proc>& out) {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W p{sizeof p};
    for (BOOL more = Process32FirstW(s, &p); more; more = Process32NextW(s, &p)) out.push_back({p.th32ProcessID, p.szExeFile});
    CloseHandle(s); return true;
}
// A crash leaves the stop time at 0. The entry is real only if a program of that name was already there when the use began.
inline bool running(const std::vector<Proc>& procs, const std::wstring& key, ULONGLONG from) {
    size_t k = key.find_last_of(L'#'); const wchar_t* exe = k == std::wstring::npos ? key.c_str() : key.c_str() + k + 1;
    if (!*exe) return true;
    for (auto& p : procs) if (!_wcsicmp(p.exe.c_str(), exe)) {
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, p.pid); if (!h) return true;
        FILETIME cr, ex, kr, us; const bool ok = GetProcessTimes(h, &cr, &ex, &kr, &us) != 0; CloseHandle(h);
        if (!ok || ((ULONGLONG)cr.dwHighDateTime << 32 | cr.dwLowDateTime) <= from) return true;
    }
    return false;
}
inline void anyone(Seen& r, Sign sign, HKEY root, const std::wstring& path, const std::wstring& self, ULONGLONG booted, const wchar_t* tag, const std::vector<Proc>* procs, bool top = true) {
    HKEY k; if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &k)) return; wchar_t name[512];
    for (DWORD i = 0;; i++) {
        DWORD n = ARRAYSIZE(name); LSTATUS s = RegEnumKeyExW(k, i, name, &n, nullptr, nullptr, nullptr, nullptr); if (s == ERROR_MORE_DATA) continue; if (s) break;
        if (top && !_wcsicmp(name, L"NonPackaged")) { anyone(r, sign, root, path + L"\\NonPackaged", self, booted, tag, procs, false); continue; }
        if (!_wcsicmp(name, self.c_str()) || (top && (StrStrIW(name, L"teleprompter") || StrStrIW(name, L"veilprompter")))) continue;      // this app listens too, when the voice is followed
        HKEY one; if (RegOpenKeyExW(k, name, 0, KEY_READ, &one)) continue;
        ULONGLONG from = 0; if (inUse(one, from) && (top ? booted <= SLACK || from > booted - SLACK : !procs || running(*procs, name, from))) r.add(sign, std::wstring(tag) + L":" + name); RegCloseKey(one);
    }
    RegCloseKey(k);
}
inline void recorder(Seen& r, const std::vector<Proc>& procs) {      // programs that are there only to record or to share a screen
    static const wchar_t* names[] = {L"obs64.exe", L"obs32.exe", L"CptHost.exe", L"CamtasiaRecorder.exe", L"bdcam.exe", L"Streamlabs OBS.exe", L"Streamlabs Desktop.exe"};
    for (auto& p : procs) for (auto n : names) if (!_wcsicmp(p.exe.c_str(), n)) r.add(RECORDER, n);
}
inline Seen look() {
    Seen r; wchar_t me[MAX_PATH] = L""; GetModuleFileNameW(nullptr, me, MAX_PATH); std::wstring self = me; for (auto& c : self) if (c == L'\\') c = L'#';
    FILETIME f; GetSystemTimeAsFileTime(&f); const ULONGLONG booted = ((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) - GetTickCount64() * 10000;
    std::vector<Proc> procs; const bool snap = snapshot(procs); const auto* live = snap ? &procs : nullptr;      // one snapshot per look
    const std::wstring store = std::wstring(STORE) + L"\\";
    for (const wchar_t* c : {L"microphone", L"webcam"}) anyone(r, CALL, HKEY_CURRENT_USER, store + c, self, booted, c, live);
    for (const wchar_t* c : {L"graphicsCaptureWithoutBorder", L"graphicsCaptureProgrammatic"}) anyone(r, CAPTURE, HKEY_CURRENT_USER, store + c, self, booted, c, live);      // few programs show up here
    if (snap) recorder(r, procs);
    QUERY_USER_NOTIFICATION_STATE q; if (SUCCEEDED(SHQueryUserNotificationState(&q))) { if (q == QUNS_BUSY || q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE) r.add(SHOW, L""); if (q == QUNS_NOT_PRESENT) r.add(AWAY, L""); }
    return r;
}
inline const wchar_t* why(unsigned s, bool brief = false) {      // the most telling one
    if (brief) return s & CALL ? L"mic or camera on" : s & CAPTURE ? L"screen captured" : s & RECORDER ? L"recorder open" : s & SCREEN ? L"new screen" : s & SHOW ? L"full screen" : s & AWAY ? L"PC was locked" : L"";
    return s & CALL ? L"microphone or camera in use" : s & CAPTURE ? L"the screen is being captured" : s & RECORDER ? L"a recorder is open" : s & SCREEN ? L"another screen is connected" : s & SHOW ? L"something is full screen" : s & AWAY ? L"the PC was locked" : L"";
}
}
