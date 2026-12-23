// While the window is open to everybody, this looks out for the moments in which it should not be: a call, a recording, a full-screen
// show, a locked PC. Windows has no way to ask "is my screen being shared", so these are signs and not proof. That is why the
// window starts hidden every time, and why these signs only ever hide it and never show it.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <set>
#include <string>

namespace watch {
enum Sign : unsigned { CALL = 1, CAPTURE = 2, RECORDER = 4, SHOW = 8, AWAY = 16, SCREEN = 32 };

// Windows keeps, for its privacy page, when each program last used the microphone and the camera. While one is in use its stop time is 0.
inline bool inUse(HKEY k, ULONGLONG booted) {
    ULONGLONG from = 0, to = 1; DWORD n = sizeof from; if (RegGetValueW(k, nullptr, L"LastUsedTimeStart", RRF_RT_REG_QWORD, nullptr, &from, &n)) return false;
    n = sizeof to; if (RegGetValueW(k, nullptr, L"LastUsedTimeStop", RRF_RT_REG_QWORD, nullptr, &to, &n)) return false;
    return !to && from > booted;      // an older one was left behind when the PC lost its power
}
struct Seen { unsigned signs = 0; std::set<std::wstring> who; void add(Sign s, const std::wstring& name) { signs |= s; who.insert(std::to_wstring((unsigned)s) + L" " + name); } };      // who: each sign with the program behind it, so that a second call is not taken for the first
inline unsigned signOf(const std::wstring& w) { return (unsigned)_wtoi(w.c_str()); }
inline void anyone(Seen& r, Sign sign, HKEY root, const std::wstring& path, const std::wstring& self, ULONGLONG booted, bool top = true) {
    HKEY k; if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &k)) return; wchar_t name[512];
    for (DWORD i = 0;; i++) {
        DWORD n = ARRAYSIZE(name); LSTATUS s = RegEnumKeyExW(k, i, name, &n, nullptr, nullptr, nullptr, nullptr); if (s == ERROR_MORE_DATA) continue; if (s) break;
        if (top && !_wcsicmp(name, L"NonPackaged")) { anyone(r, sign, root, path + L"\\NonPackaged", self, booted, false); continue; }
        if (!_wcsicmp(name, self.c_str()) || (top && StrStrIW(name, L"teleprompter"))) continue;      // this app listens too, when the voice is followed
        HKEY one; if (!RegOpenKeyExW(k, name, 0, KEY_READ, &one)) { if (inUse(one, booted)) r.add(sign, name); RegCloseKey(one); }
    }
    RegCloseKey(k);
}
inline void recorder(Seen& r) {      // programs that are there only to record or to share a screen
    static const wchar_t* names[] = {L"obs64.exe", L"obs32.exe", L"CptHost.exe", L"CamtasiaRecorder.exe", L"bdcam.exe", L"Streamlabs OBS.exe", L"Streamlabs Desktop.exe"};
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return; PROCESSENTRY32W p{sizeof p};
    for (BOOL more = Process32FirstW(s, &p); more; more = Process32NextW(s, &p)) for (auto n : names) if (!_wcsicmp(p.szExeFile, n)) r.add(RECORDER, n);
    CloseHandle(s);
}
inline Seen look() {
    Seen r; wchar_t me[MAX_PATH] = L""; GetModuleFileNameW(nullptr, me, MAX_PATH); std::wstring self = me; for (auto& c : self) if (c == L'\\') c = L'#';
    FILETIME f; GetSystemTimeAsFileTime(&f); const ULONGLONG booted = ((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) - GetTickCount64() * 10000;
    const std::wstring store = L"Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\";
    for (const wchar_t* c : {L"microphone", L"webcam"}) anyone(r, CALL, HKEY_CURRENT_USER, store + c, self, booted);
    for (const wchar_t* c : {L"graphicsCaptureWithoutBorder", L"graphicsCaptureProgrammatic"}) anyone(r, CAPTURE, HKEY_CURRENT_USER, store + c, self, booted);      // few programs show up here
    recorder(r);
    QUERY_USER_NOTIFICATION_STATE q; if (SUCCEEDED(SHQueryUserNotificationState(&q))) { if (q == QUNS_BUSY || q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE) r.add(SHOW, L""); if (q == QUNS_NOT_PRESENT) r.add(AWAY, L""); }
    return r;
}
inline const wchar_t* why(unsigned s, bool brief = false) {      // the most telling one
    if (brief) return s & CALL ? L"mic or camera on" : s & CAPTURE ? L"screen captured" : s & RECORDER ? L"recorder open" : s & SCREEN ? L"new screen" : s & SHOW ? L"full screen" : s & AWAY ? L"PC was locked" : L"";
    return s & CALL ? L"microphone or camera in use" : s & CAPTURE ? L"the screen is being captured" : s & RECORDER ? L"a recorder is open" : s & SCREEN ? L"another screen is connected" : s & SHOW ? L"something is full screen" : s & AWAY ? L"the PC was locked" : L"";
}
}
