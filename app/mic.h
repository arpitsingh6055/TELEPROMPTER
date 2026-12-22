// The microphones of this PC: which there are, which one to use, which one a call is using, and whether sound arrives.
#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <string>
#include <vector>

namespace mic {
using Microsoft::WRL::ComPtr;
struct Device { std::wstring id, name, by; bool standard = false, muted = false; };      // by: the app that is recording from it now
struct Scan { std::vector<Device> all; std::wstring target; int use = -1, call = -1; bool missing = false; int accessDenied = 0; };      // indexes into all: the one to use, and the one a call has open

inline std::wstring exeOf(DWORD pid, bool* denied = nullptr) {
    std::wstring s; wchar_t p[MAX_PATH]; DWORD n = MAX_PATH;
    if (HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        if (QueryFullProcessImageNameW(h, 0, p, &n)) s = p;
        CloseHandle(h);
    } else if (denied && GetLastError() == ERROR_ACCESS_DENIED) {
        *denied = true;
    }
    size_t slash = s.find_last_of(L'\\');
    if (slash != std::wstring::npos) s = s.substr(slash + 1);
    if (s.size() > 4) s.resize(s.size() - 4);
    return s;
}
struct ProcessParents {
    bool loaded = false;
    std::vector<std::pair<DWORD, DWORD>> links;
    DWORD parentOf(DWORD pid) {
        if (!loaded) {
            loaded = true;
            HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            PROCESSENTRY32W e{}; e.dwSize = sizeof e;
            if (s != INVALID_HANDLE_VALUE) {
                for (BOOL ok = Process32FirstW(s, &e); ok; ok = Process32NextW(s, &e)) links.push_back({e.th32ProcessID, e.th32ParentProcessID});
                CloseHandle(s);
            }
        }
        for (const auto& kv : links) if (kv.first == pid) return kv.second;
        return 0;
    }
};
// The name people know the app by. rank: meeting apps before browsers, browsers before everything else.
inline std::wstring appName(DWORD pid, int& rank, ProcessParents& parents, int& deniedCount) {
    static const struct { const wchar_t *exe, *name; int rank; } known[] = {{L"zoom", L"Zoom", 3}, {L"ms-teams", L"Teams", 3}, {L"teams", L"Teams", 3}, {L"webexhost", L"Webex", 3}, {L"ciscocollabhost", L"Webex", 3}, {L"slack", L"Slack", 3}, {L"discord", L"Discord", 3}, {L"skype", L"Skype", 3},
        {L"chrome", L"Chrome", 2}, {L"msedge", L"Edge", 2}, {L"firefox", L"Firefox", 2}, {L"brave", L"Brave", 2}, {L"opera", L"Opera", 2}, {L"obs64", L"OBS", 1}};
    bool denied = false;
    std::wstring exe = exeOf(pid, &denied);
    for (int i = 0; i < 4 && !_wcsicmp(exe.c_str(), L"msedgewebview2"); i++) { pid = parents.parentOf(pid); if (!pid) break; exe = exeOf(pid, &denied); }      // Teams records through a part of Edge; the app itself is further up
    if (denied) deniedCount++;
    for (auto& k : known) if (!_wcsicmp(k.exe, exe.c_str())) { rank = k.rank; return k.name; }
    rank = 0; return exe.empty() ? L"Another app" : exe;
}
// chosen: the id of the microphone the user picked, or empty for automatic, which is the one a call uses and otherwise the one Windows gives to calls.
inline void choose(Scan& s, const std::wstring& chosen) {
    s.use = -1; for (int i = 0; i < (int)s.all.size(); i++) if (!chosen.empty() && s.all[i].id == chosen) s.use = i;
    s.missing = !chosen.empty() && s.use < 0; if (s.use < 0) s.use = s.call;
    for (int i = 0; s.use < 0 && i < (int)s.all.size(); i++) if (s.all[i].standard) s.use = i;
    if (s.use < 0 && !s.all.empty()) s.use = 0;
    s.target = s.use < 0 ? L"" : s.all[s.use].id;
}
inline Scan scan(IMMDeviceEnumerator* en, const std::wstring& chosen, bool identifyCallApps = true) {
    static const PROPERTYKEY nameKey = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};
    Scan r; std::wstring standard; int best = -1; ProcessParents parents;
    auto idOf = [](IMMDevice* d) { LPWSTR p = nullptr; std::wstring s; if (d && SUCCEEDED(d->GetId(&p))) s = p; CoTaskMemFree(p); return s; };
    { ComPtr<IMMDevice> d; if (SUCCEEDED(en->GetDefaultAudioEndpoint(eCapture, eCommunications, &d))) standard = idOf(d.Get()); }
    ComPtr<IMMDeviceCollection> all; UINT n = 0; if (SUCCEEDED(en->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &all))) all->GetCount(&n);
    for (UINT i = 0; i < n; i++) {
        ComPtr<IMMDevice> d; if (FAILED(all->Item(i, &d))) continue; Device m; m.id = idOf(d.Get()); m.standard = m.id == standard; m.name = L"Microphone";
        ComPtr<IPropertyStore> ps; if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &ps))) { PROPVARIANT v; PropVariantInit(&v); if (SUCCEEDED(ps->GetValue(nameKey, &v)) && v.vt == VT_LPWSTR && v.pwszVal) m.name = v.pwszVal; PropVariantClear(&v); }
        ComPtr<IAudioEndpointVolume> vol; if (SUCCEEDED(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**)vol.GetAddressOf()))) { BOOL mute = FALSE; float level = 1; vol->GetMute(&mute); vol->GetMasterVolumeLevelScalar(&level); m.muted = mute || level < .005f; }
        if (identifyCallApps) {
            ComPtr<IAudioSessionManager2> sm; ComPtr<IAudioSessionEnumerator> se; int count = 0;
            if (SUCCEEDED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**)sm.GetAddressOf())) && SUCCEEDED(sm->GetSessionEnumerator(&se))) se->GetCount(&count);
            for (int k = 0, top = -1; k < count; k++) {
                ComPtr<IAudioSessionControl> c; ComPtr<IAudioSessionControl2> c2; AudioSessionState st; DWORD pid = 0;
                if (FAILED(se->GetSession(k, &c)) || FAILED(c->GetState(&st)) || st != AudioSessionStateActive || FAILED(c.As(&c2)) || FAILED(c2->GetProcessId(&pid)) || !pid || pid == GetCurrentProcessId()) continue;
                int rank; std::wstring by = appName(pid, rank, parents, r.accessDenied);
                if (rank > top) { top = rank; m.by = by; }
                if (rank > best) { best = rank; r.call = (int)r.all.size(); }
            }
        }
        r.all.push_back(m);
    }
    choose(r, chosen); return r;
}

// What the wave and the verdict are made of. The listening thread feeds it 20 ms at a time; the window reads it.
class Meter {
public:
    static constexpr int KEEP = 512, STEP = 3;      // STEP: blocks in one bar, 60 ms
    static constexpr float LOW = -60, HIGH = -12, FAINT = -50;      // dBFS: bottom and top of a bar, and speech too weak to rely on
private:
    std::atomic<float> level[KEEP] = {}; std::atomic<unsigned> at{0}; std::atomic<ULONGLONG> begun{0}, sound{0}, spoke{0}, clipped{0}; std::atomic<float> voice{-100}; std::atomic<int> top_{0}; float hot = 0;
public:
    Meter() { reset(); }
    void reset() { for (auto& l : level) l = -100; sound = spoke = clipped = 0; voice = -100; hot = 0; begun = GetTickCount64(); }
    void feed(const short* s, int n, bool speaking) {
        double sum = 0, sq = 0; int flat = 0, top = 0; for (int i = 0; i < n; i++) { sum += s[i]; sq += (double)s[i] * s[i]; int a = std::abs((int)s[i]); top = std::max(top, a); flat += a >= 32700; }
        double mean = sum / n; float db = (float)(10 * std::log10(std::max(0., sq / n - mean * mean) / (32768. * 32768) + 1e-10)); ULONGLONG now = GetTickCount64();
        level[at % KEEP] = db; at++; top_ = top; if (top) sound = now;
        hot = std::max(0.f, hot + (flat >= 3 ? 1.f : -.05f)); if (hot > 3) { clipped = now; hot = 3; }
        if (speaking && db > -80) { voice = spoke + 1500 < now ? db : voice + (std::max(db, voice - 12) - voice) * .1f; spoke = now; }      // the gaps inside a word do not count against it
    }
    float bar(int back) const {      // the loudest block of one bar as 0..1; 0 is the newest finished bar
        int end = (int)(at / STEP) - back; float db = -100; for (int i = 1; i <= STEP && end * STEP - i >= 0; i++) db = std::max(db, level[(end * STEP - i) % KEEP].load()); return std::clamp((db - LOW) / (HIGH - LOW), 0.f, 1.f);
    }
    int peak() const { return top_; }
    float voiceLevel() const { return voice; }
    ULONGLONG since() const { return begun; }
    ULONGLONG lastSound() const { return sound; }
    ULONGLONG lastSpeech() const { return spoke; }
    ULONGLONG lastClip() const { return clipped; }
};
}
