// Privacy-preserving runtime diagnostics (OFF by default, zero script text or PII, local JSON/CSV export + SHA-256 verification + deletion).
#pragma once
#include <windows.h>
#include <cstdio>
#include <deque>
#include <mutex>
#include <string>

namespace diag {

struct Event {
    std::string utc;
    std::string kind;      // "warning", "error", "recovery", "info"
    std::string category;  // e.g. "capture_affinity", "display", "graphics", "hotkeys", "clipboard", "mic", "lifecycle"
    std::string message;   // strictly technical descriptions; never script text, clipboard text, or PII
    DWORD win32Error = 0;
    HRESULT hresult = S_OK;
};

struct Snapshot {
    std::string appVersion = "1.3.0.0";
#ifdef _M_ARM64
    std::string architecture = "arm64";
#else
    std::string architecture = "x64";
#endif
#ifdef CAPTURE_CONTROL
    std::string buildType = "test_control";
#else
    std::string buildType = "release";
#endif
    std::string osVersion;
    std::string testId;
    bool elevated = false;
    bool dwmComposing = false;
    bool remoteSession = false;
    bool displayDuplicated = false;
    int monitorCount = 0;
    UINT dpi = 96;
    std::string graphicsBackend;
    std::string dxgiAdapter;
    int dxgiAdapterCount = 0;
    bool dxgiSoftwareAdapter = false;
    std::string presentationMode;
    bool alwaysOnTop = true;
    DWORD displayAffinity = 0;
    bool captureFlagVerified = false;
    bool captureSelfCheckVisible = false;
    bool globalHotkeysEnabled = true;
    int hotkeysRegistered = 0;
    int hotkeysFailed = 0;
    DWORD lastHotkeyError = 0;
    bool micActive = false;
    std::string micVerdict;
    double lastFrameRenderMs = 0.0;
    double lastCaptureCheckMs = 0.0;
    double lastDisplayPollMs = 0.0;
};

class Logger {
    std::mutex mu_;
    bool enabled_ = false;
    std::deque<Event> events_;
    Snapshot snap_;
    static constexpr size_t MAX_EVENTS = 256;

    static std::string utcNow() {
        SYSTEMTIME st{};
        GetSystemTime(&st);
        char buf[32];
        snprintf(buf, sizeof(buf), "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
        return buf;
    }

    static std::string jsonEscape(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 8);
        for (unsigned char c : s) {
            if (c == '"') out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else if (c < 0x20) {
                char hex[8];
                snprintf(hex, sizeof(hex), "\\u%04x", c);
                out += hex;
            } else out += (char)c;
        }
        return out;
    }

    static std::string csvEscape(const std::string& s) {
        std::string out = "\"";
        for (char c : s) {
            if (c == '"') out += "\"\"";
            else if (c == '\r' || c == '\n') out += ' ';
            else out += c;
        }
        out += "\"";
        return out;
    }

    static bool writeAtomic(const std::wstring& path, const std::string& payload) {
        std::wstring part = path + L".part";
        HANDLE f = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        BOOL ok = WriteFile(f, payload.data(), (DWORD)payload.size(), &written, nullptr) && written == payload.size();
        CloseHandle(f);
        if (ok) ok = MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
        else DeleteFileW(part.c_str());
        return ok != FALSE;
    }

    static bool readExact(const std::wstring& path, std::string& out) {
        HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER sz{};
        if (!GetFileSizeEx(f, &sz) || sz.QuadPart > (4LL << 20)) { CloseHandle(f); return false; }
        out.resize((size_t)sz.QuadPart);
        DWORD got = 0;
        BOOL ok = ReadFile(f, out.empty() ? nullptr : &out[0], (DWORD)out.size(), &got, nullptr);
        CloseHandle(f);
        if (!ok) return false;
        out.resize(got);
        return true;
    }

public:
    static std::string narrow(const std::wstring& w) {
        if (w.empty()) return "";
        int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        std::string s(n, 0);
        if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
        return s;
    }

    // Computes SHA-256 hex digest using Windows CNG (bcrypt.dll, loaded from System32).
    static std::string sha256Hex(const std::string& data) {
        using OpenAlgFn = LONG(WINAPI*)(HANDLE*, LPCWSTR, LPCWSTR, ULONG);
        using CloseAlgFn = LONG(WINAPI*)(HANDLE, ULONG);
        using CreateHashFn = LONG(WINAPI*)(HANDLE, HANDLE*, PUCHAR, ULONG, PUCHAR, ULONG, ULONG);
        using HashDataFn = LONG(WINAPI*)(HANDLE, PUCHAR, ULONG, ULONG);
        using FinishHashFn = LONG(WINAPI*)(HANDLE, PUCHAR, ULONG, ULONG);
        using DestroyHashFn = LONG(WINAPI*)(HANDLE);

        HMODULE mod = LoadLibraryExW(L"bcrypt.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!mod) return "";
        auto pOpen = (OpenAlgFn)(void*)GetProcAddress(mod, "BCryptOpenAlgorithmProvider");
        auto pClose = (CloseAlgFn)(void*)GetProcAddress(mod, "BCryptCloseAlgorithmProvider");
        auto pCreate = (CreateHashFn)(void*)GetProcAddress(mod, "BCryptCreateHash");
        auto pData = (HashDataFn)(void*)GetProcAddress(mod, "BCryptHashData");
        auto pFinish = (FinishHashFn)(void*)GetProcAddress(mod, "BCryptFinishHash");
        auto pDestroy = (DestroyHashFn)(void*)GetProcAddress(mod, "BCryptDestroyHash");
        if (!pOpen || !pClose || !pCreate || !pData || !pFinish || !pDestroy) return "";

        HANDLE alg = nullptr, hash = nullptr;
        UCHAR digest[32]{};
        bool ok = false;
        if (pOpen(&alg, L"SHA256", nullptr, 0) == 0) {
            if (pCreate(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
                if (pData(hash, (PUCHAR)(data.empty() ? "" : data.data()), (ULONG)data.size(), 0) == 0 &&
                    pFinish(hash, digest, sizeof(digest), 0) == 0) {
                    ok = true;
                }
                pDestroy(hash);
            }
            pClose(alg, 0);
        }
        if (!ok) return "";
        static const char hex[] = "0123456789abcdef";
        std::string out(64, '0');
        for (size_t i = 0; i < 32; i++) {
            out[i * 2] = hex[(digest[i] >> 4) & 0xf];
            out[i * 2 + 1] = hex[digest[i] & 0xf];
        }
        return out;
    }

    void setEnabled(bool on) {
        std::lock_guard<std::mutex> l(mu_);
        enabled_ = on;
        if (!on) events_.clear();
    }

    bool isEnabled() {
        std::lock_guard<std::mutex> l(mu_);
        return enabled_;
    }

    void clearEvents() {
        std::lock_guard<std::mutex> l(mu_);
        events_.clear();
    }

    void updateSnapshot(const Snapshot& s) {
        std::lock_guard<std::mutex> l(mu_);
        snap_ = s;
    }

    void record(const std::string& kind, const std::string& category, const std::string& message, DWORD win32Err = 0, HRESULT hr = S_OK) {
        std::lock_guard<std::mutex> l(mu_);
        if (!enabled_) return;
        if (events_.size() >= MAX_EVENTS) events_.pop_front();
        events_.push_back({utcNow(), kind, category, message, win32Err, hr});
    }

    std::string toJson() {
        std::lock_guard<std::mutex> l(mu_);
        std::string j = "{\n";
        j += "  \"generated_utc\": \"" + utcNow() + "\",\n";
        j += "  \"diagnostics_enabled\": " + std::string(enabled_ ? "true" : "false") + ",\n";
        j += "  \"test_id\": \"" + jsonEscape(snap_.testId) + "\",\n";
        j += "  \"application\": {\n";
        j += "    \"name\": \"VeilPrompter\",\n";
        j += "    \"version\": \"" + jsonEscape(snap_.appVersion) + "\",\n";
        j += "    \"architecture\": \"" + jsonEscape(snap_.architecture) + "\",\n";
        j += "    \"build_type\": \"" + jsonEscape(snap_.buildType) + "\",\n";
        j += "    \"elevated\": " + std::string(snap_.elevated ? "true" : "false") + "\n";
        j += "  },\n";
        j += "  \"environment\": {\n";
        j += "    \"os_version\": \"" + jsonEscape(snap_.osVersion) + "\",\n";
        j += "    \"dwm_composing\": " + std::string(snap_.dwmComposing ? "true" : "false") + ",\n";
        j += "    \"remote_session\": " + std::string(snap_.remoteSession ? "true" : "false") + ",\n";
        j += "    \"display_duplicated\": " + std::string(snap_.displayDuplicated ? "true" : "false") + ",\n";
        j += "    \"monitor_count\": " + std::to_string(snap_.monitorCount) + ",\n";
        j += "    \"dpi\": " + std::to_string(snap_.dpi) + ",\n";
        j += "    \"graphics_backend\": \"" + jsonEscape(snap_.graphicsBackend) + "\",\n";
        j += "    \"dxgi_adapter\": \"" + jsonEscape(snap_.dxgiAdapter) + "\",\n";
        j += "    \"dxgi_adapter_count\": " + std::to_string(snap_.dxgiAdapterCount) + ",\n";
        j += "    \"dxgi_software_adapter\": " + std::string(snap_.dxgiSoftwareAdapter ? "true" : "false") + "\n";
        j += "  },\n";
        j += "  \"state\": {\n";
        j += "    \"presentation_mode\": \"" + jsonEscape(snap_.presentationMode) + "\",\n";
        j += "    \"always_on_top\": " + std::string(snap_.alwaysOnTop ? "true" : "false") + ",\n";
        char hexAff[16];
        snprintf(hexAff, sizeof(hexAff), "0x%lx", (unsigned long)snap_.displayAffinity);
        j += "    \"display_affinity\": \"" + std::string(hexAff) + "\",\n";
        j += "    \"capture_flag_verified\": " + std::string(snap_.captureFlagVerified ? "true" : "false") + ",\n";
        j += "    \"capture_self_check_visible\": " + std::string(snap_.captureSelfCheckVisible ? "true" : "false") + "\n";
        j += "  },\n";
        j += "  \"permissions\": {\n";
        j += "    \"clipboard_access\": \"user_initiated_only\",\n";
        j += "    \"global_hotkeys_enabled\": " + std::string(snap_.globalHotkeysEnabled ? "true" : "false") + ",\n";
        j += "    \"hotkeys_registered\": " + std::to_string(snap_.hotkeysRegistered) + ",\n";
        j += "    \"hotkeys_failed\": " + std::to_string(snap_.hotkeysFailed) + ",\n";
        j += "    \"last_hotkey_error\": " + std::to_string(snap_.lastHotkeyError) + ",\n";
        j += "    \"microphone_active\": " + std::string(snap_.micActive ? "true" : "false") + ",\n";
        j += "    \"microphone_verdict\": \"" + jsonEscape(snap_.micVerdict) + "\"\n";
        j += "  },\n";
        j += "  \"performance\": {\n";
        char pbuf[128];
        snprintf(pbuf, sizeof(pbuf), "%.3f, \"capture_check_ms\": %.3f, \"display_poll_ms\": %.3f",
            snap_.lastFrameRenderMs, snap_.lastCaptureCheckMs, snap_.lastDisplayPollMs);
        j += "    \"frame_render_ms\": " + std::string(pbuf) + "\n";
        j += "  },\n";
        j += "  \"events\": [\n";
        for (size_t i = 0; i < events_.size(); i++) {
            const auto& e = events_[i];
            char hexHr[16];
            snprintf(hexHr, sizeof(hexHr), "0x%08lx", (unsigned long)e.hresult);
            j += "    {\"timestamp\": \"" + jsonEscape(e.utc) + "\", \"kind\": \"" + jsonEscape(e.kind) +
                 "\", \"category\": \"" + jsonEscape(e.category) + "\", \"message\": \"" + jsonEscape(e.message) +
                 "\", \"win32_error\": " + std::to_string(e.win32Error) + ", \"hresult\": \"" + std::string(hexHr) + "\"}";
            if (i + 1 < events_.size()) j += ",";
            j += "\n";
        }
        j += "  ]\n}\n";
        return j;
    }

    std::string toCsv() {
        std::lock_guard<std::mutex> l(mu_);
        std::string c = "timestamp_utc,kind,category,message,win32_error,hresult,app_version,os_version,presentation_mode,display_affinity,graphics_backend,test_id\n";
        char hexAff[16];
        snprintf(hexAff, sizeof(hexAff), "0x%lx", (unsigned long)snap_.displayAffinity);
        if (events_.empty()) {
            c += csvEscape(utcNow()) + ",info,snapshot," + csvEscape("Diagnostic snapshot (no recorded events)") + ",0,0x00000000," +
                 csvEscape(snap_.appVersion) + "," + csvEscape(snap_.osVersion) + "," + csvEscape(snap_.presentationMode) + "," +
                 csvEscape(hexAff) + "," + csvEscape(snap_.graphicsBackend) + "," + csvEscape(snap_.testId) + "\n";
        } else {
            for (const auto& e : events_) {
                char hexHr[16];
                snprintf(hexHr, sizeof(hexHr), "0x%08lx", (unsigned long)e.hresult);
                c += csvEscape(e.utc) + "," + csvEscape(e.kind) + "," + csvEscape(e.category) + "," + csvEscape(e.message) + "," +
                     std::to_string(e.win32Error) + "," + csvEscape(hexHr) + "," +
                     csvEscape(snap_.appVersion) + "," + csvEscape(snap_.osVersion) + "," + csvEscape(snap_.presentationMode) + "," +
                     csvEscape(hexAff) + "," + csvEscape(snap_.graphicsBackend) + "," + csvEscape(snap_.testId) + "\n";
            }
        }
        return c;
    }

    bool exportWithIntegrity(const std::wstring& path, const std::string& payload) {
        if (!writeAtomic(path, payload)) return false;
        std::string hash = sha256Hex(payload);
        if (!hash.empty()) {
            std::wstring leaf = path.substr(path.find_last_of(L"\\/") + 1);
            std::string sidecar = hash + "  " + narrow(leaf) + "\n";
            if (!writeAtomic(path + L".sha256", sidecar)) return false;
        }
        std::string verifyBuf;
        if (!readExact(path, verifyBuf) || verifyBuf != payload) return false;
        if (!hash.empty() && sha256Hex(verifyBuf) != hash) return false;
        return true;
    }

    bool exportJsonFile(const std::wstring& path) { return exportWithIntegrity(path, toJson()); }
    bool exportCsvFile(const std::wstring& path) { return exportWithIntegrity(path, toCsv()); }

    static bool deleteDiagnosticsFiles(const std::wstring& dir) {
        bool ok = true;
        for (const wchar_t* name : {L"\\diagnostics.json", L"\\diagnostics.json.sha256", L"\\diagnostics.csv", L"\\diagnostics.csv.sha256"}) {
            std::wstring p = dir + name;
            if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) {
                if (!DeleteFileW(p.c_str())) ok = false;
            }
        }
        return ok;
    }
};

} // namespace diag
