// Every script that somebody writes or pastes here is kept as a file of its own, so a new one never takes the place of an old one.
// script.txt stays what it was: the script that is open. The same words are also in scripts\<id>.txt, and that is where the list comes from.
#pragma once

namespace library {
struct Item { std::wstring id, text, title; int words = 0, points = 0; ULONGLONG when = 0; };
static const size_t MOST = 100;      // that many are listed, the newest first. Older ones stay in the folder
static std::vector<Item> all; static bool ready = false; static int top = 0, armed = -1; static ULONGLONG armedAt = 0;      // armed: the row that asks for a second press before it is deleted
static std::wstring now;      // the id of the script that is open. Empty: it has no file yet, or belongs to a file of the user
static std::atomic<int> run{0};

static bool blank(const std::wstring& t) { return t.find_first_not_of(L" \r\n\t") == std::wstring::npos; }
static std::wstring folder() { return dataDir() + L"\\scripts"; }
static std::wstring fileOf(const std::wstring& id) { return folder() + L"\\" + id + L".txt"; }
static std::wstring newId() {
    static int n = 0; SYSTEMTIME t; GetSystemTime(&t); wchar_t b[64]; std::wstring id;
    do { swprintf(b, 64, L"%04d%02d%02d-%02d%02d%02d-%03d%d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, n++ % 10); id = b; } while (GetFileAttributesW(fileOf(id).c_str()) != INVALID_FILE_ATTRIBUTES);
    return id;
}
// The open script goes to both places. A script that is a file of the user is not copied: it has a place already.
static void keep(const std::wstring& t, bool usersFile) {
    writeFile(dataDir() + L"\\script.txt", t); if (usersFile || blank(t) || t == SAMPLE) return;
    if (now.empty()) { CreateDirectoryW(folder().c_str(), nullptr); now = newId(); } writeFile(fileOf(now), t);
}
static std::string bytes(const std::wstring& p) {
    std::string b; HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return b;
    LARGE_INTEGER z{}; DWORD n = 0; if (GetFileSizeEx(f, &z) && z.QuadPart <= 4 << 20) { b.resize((size_t)z.QuadPart); if (!ReadFile(f, b.empty() ? nullptr : &b[0], (DWORD)b.size(), &n, nullptr)) n = 0; b.resize(n); } CloseHandle(f); return b;
}
static std::vector<std::pair<ULONGLONG, std::wstring>> files(long long size = -1) {      // when each was written, and its id. The newest first
    std::vector<std::pair<ULONGLONG, std::wstring>> v; WIN32_FIND_DATAW w; HANDLE n = FindFirstFileW((folder() + L"\\*.txt").c_str(), &w); if (n == INVALID_HANDLE_VALUE) return v;
    do { std::wstring f = w.cFileName; if (w.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || f.size() < 5 || (size >= 0 && (w.nFileSizeHigh || w.nFileSizeLow != (DWORD)size))) continue; v.push_back({(ULONGLONG)w.ftLastWriteTime.dwHighDateTime << 32 | w.ftLastWriteTime.dwLowDateTime, f.substr(0, f.size() - 4)}); } while (FindNextFileW(n, &w));
    FindClose(n); std::sort(v.rbegin(), v.rend()); return v;
}
static void recognize() {      // at the start: which of them is the script that is open. If none is, it gets a file of its own when it is saved
    now.clear(); const std::string t = bytes(dataDir() + L"\\script.txt"); if (t.empty()) return; for (auto& f : files((long long)t.size())) if (bytes(fileOf(f.second)) == t) { now = f.second; return; }
}
static std::wstring titleOf(const Parsed& p) {      // the first section title that says something, or else the first line
    std::wstring t; for (auto& s : p.sections) if (!blank(s.name)) { t = s.name; break; }
    for (size_t a = 0; blank(t) && a < p.text.size();) { size_t e = std::min(p.text.find(L'\n', a), p.text.size()); t = p.text.substr(a, e - a); a = e + 1; }
    const size_t k = t.find_first_not_of(L" \t\x2022[-*"); t = k == std::wstring::npos ? L"" : t.substr(k, 120); return t;
}
static void find() {      // on a thread of its own, because a disk can be slow
    ready = false; armed = -1; std::thread([](HWND h, int mine) {
        allWritten(); auto v = new std::vector<Item>; std::vector<std::string> seen;
        for (auto& f : files()) {
            if (run != mine || v->size() >= MOST) break; const std::string b = bytes(fileOf(f.second)); if (b.empty() || std::find(seen.begin(), seen.end(), b) != seen.end()) continue; seen.push_back(b);      // the same words are listed once
            const int n = MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), nullptr, 0); Item i; i.text.resize(n); MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), &i.text[0], n); if (!i.text.empty() && i.text[0] == 0xFEFF) i.text.erase(0, 1); if (blank(i.text)) continue;
            Parsed p = parse(i.text); i.id = f.second; i.when = f.first; i.words = p.words; i.points = p.points && p.pointWords * 2 >= p.words ? p.points : 0; i.title = titleOf(p); v->push_back(std::move(i));
        }
        if (run != mine || !PostMessageW(h, WM_APP + 27, mine, (LPARAM)v)) delete v;
    }, A.h, ++run).detach();
}
static void remove(size_t i) {
    if (i >= all.size() || all[i].id == now) return; const std::wstring p = fileOf(all[i].id); all.erase(all.begin() + i); armed = -1; ++run;
    std::thread([p] { allWritten(); DeleteFileW(p.c_str()); }).detach();      // it may still be on its way to the disk
}
static std::wstring dayOf(ULONGLONG when) {      // today with the time, this year with the day, and older with the year. In the way this PC writes dates
    FILETIME f{(DWORD)when, (DWORD)(when >> 32)}; SYSTEMTIME u, t, n; if (!FileTimeToSystemTime(&f, &u) || !SystemTimeToTzSpecificLocalTime(nullptr, &u, &t)) return L""; GetLocalTime(&n); wchar_t b[64] = L"";
    if (t.wYear == n.wYear && t.wMonth == n.wMonth && t.wDay == n.wDay) { GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &t, nullptr, b, 64); return std::wstring(L"Today ") + b; }
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, t.wYear == n.wYear ? 0 : DATE_SHORTDATE, &t, t.wYear == n.wYear ? L"d MMM" : nullptr, b, 64, nullptr); return b;
}
}  // namespace library
