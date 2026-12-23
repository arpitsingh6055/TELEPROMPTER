// Understands ordinary English speech on this PC: a small streaming model (Kroko, 2025) run by sherpa-onnx, both inside the program.
// Nothing is sent and nothing is stored. It writes down whatever is said, so that a remark is heard as a remark; Follower then
// looks for the words among the ones that can be seen. Built only when OWN_EAR is defined: package\ear.ps1 fetches the parts.
#pragma once
#ifdef OWN_EAR
#include <cstring>
#include "sherpa/c-api.h"
#include "voice.h"

namespace ear {
inline std::wstring wide(const char* s) { int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0); std::wstring w(std::max(0, n - 1), 0); if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n); return w; }
inline std::string narrow(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string o(std::max(0, n - 1), 0); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, o.data(), n, nullptr, nullptr); return o; }
struct Part { const void* data = nullptr; DWORD size = 0; };
inline Part part(int id) { Part p; HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA); HGLOBAL g = r ? LoadResource(nullptr, r) : nullptr; if (g) { p.data = LockResource(g); p.size = SizeofResource(nullptr, r); } return p; }
// The library reads its model from files, so they are unpacked once, next to the settings. A file of another size is written again.
inline bool unpack(const std::wstring& to, int id) {
    Part p = part(id); if (!p.data) return false; WIN32_FILE_ATTRIBUTE_DATA a{}; if (GetFileAttributesExW(to.c_str(), GetFileExInfoStandard, &a) && !a.nFileSizeHigh && a.nFileSizeLow == p.size) return true;
    std::wstring half = to + L"." + std::to_wstring(GetCurrentProcessId()); HANDLE f = CreateFileW(half.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    DWORD done = 0; bool ok = WriteFile(f, p.data, p.size, &done, nullptr) && done == p.size; CloseHandle(f); if (ok) ok = MoveFileExW(half.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (ok) return true;
    DeleteFileW(half.c_str()); return GetFileAttributesExW(to.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow == p.size;      // another window may have been quicker
}

class Ear {
    const SherpaOnnxOnlineRecognizer* rec = nullptr; const SherpaOnnxOnlineStream* stream = nullptr; std::string said;
    std::wstring clean(const char* t) const { std::wstring w = wide(t); for (auto& c : w) c = (wchar_t)towlower(c); return w; }
public:
    Ear() = default; Ear(const Ear&) = delete; Ear& operator=(const Ear&) = delete;
    ~Ear() { if (stream) SherpaOnnxDestroyOnlineStream(stream); if (rec) SherpaOnnxDestroyOnlineRecognizer(rec); }
    bool start(const std::wstring& folder) {
        CreateDirectoryW(folder.c_str(), nullptr); const std::wstring e = folder + L"\\encoder.onnx", d = folder + L"\\decoder.onnx", j = folder + L"\\joiner.onnx"; if (!unpack(e, 300) || !unpack(d, 301) || !unpack(j, 302)) return false;
        Part t = part(303); if (!t.data) return false; std::string tokens((const char*)t.data, t.size), en = narrow(e), de = narrow(d), jo = narrow(j);
        SherpaOnnxOnlineRecognizerConfig c; memset(&c, 0, sizeof c); c.feat_config.sample_rate = voice::RATE; c.feat_config.feature_dim = 80;
        c.model_config.transducer.encoder = en.c_str(); c.model_config.transducer.decoder = de.c_str(); c.model_config.transducer.joiner = jo.c_str(); c.model_config.tokens_buf = tokens.c_str(); c.model_config.tokens_buf_size = (int)tokens.size();
        c.model_config.num_threads = 1; c.model_config.provider = "cpu"; c.decoding_method = "greedy_search"; c.max_active_paths = 4;
        c.enable_endpoint = 1; c.rule1_min_trailing_silence = 1.f; c.rule2_min_trailing_silence = .6f; c.rule3_min_utterance_length = 60;
        rec = SherpaOnnxCreateOnlineRecognizer(&c); if (rec) stream = SherpaOnnxCreateOnlineStream(rec); return stream != nullptr;
    }
    // Takes a tenth of a second of sound. Tells what has been said since the last pause whenever that changes.
    template <class F> void feed(const short* s, int n, F&& got) {
        float x[1600]; n = std::min(n, 1600); for (int i = 0; i < n; i++) x[i] = s[i] / 32768.f; SherpaOnnxOnlineStreamAcceptWaveform(stream, voice::RATE, x, n);
        while (SherpaOnnxIsOnlineStreamReady(rec, stream)) SherpaOnnxDecodeOnlineStream(rec, stream);
        const SherpaOnnxOnlineRecognizerResult* r = SherpaOnnxGetOnlineStreamResult(rec, stream); std::string now = r && r->text ? r->text : ""; if (r) SherpaOnnxDestroyOnlineRecognizerResult(r);
        const bool over = SherpaOnnxOnlineStreamIsEndpoint(rec, stream) != 0; if (!now.empty() && (over || now != said)) { voice::Heard h; h.words = voice::split(clean(now.c_str())); h.final = over; h.free = true; h.confidence = 1; if (!h.words.empty()) got(h); }
        said = now; if (over) { SherpaOnnxOnlineStreamReset(rec, stream); said.clear(); }
    }
};
}
#endif
