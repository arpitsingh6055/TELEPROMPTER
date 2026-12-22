// Listening for the script. Everything runs on this PC: the audio is held in memory for as long as it takes to look at it,
// and is never stored or sent.
//
// SpeechGate decides whether somebody is speaking. Listener asks the speech recognizer that ships with Windows which of the
// script's own words it hears. Follower turns those words into a place in the script.
#pragma once
#include <windows.h>
#include <sapi.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cwctype>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace voice {
using Microsoft::WRL::ComPtr;
constexpr int RATE = 16000;      // samples a second, one channel, 16 bits: what the recognizer wants

inline std::wstring plain(const std::wstring& s) {      // "Don't," and "dont" are the same word
    std::wstring o;
    for (wchar_t c : s) if (iswalnum(c)) o += (wchar_t)towlower(c);
    return o;
}
inline std::vector<std::wstring> split(const std::wstring& s) {
    std::vector<std::wstring> v; std::wstring w;
    for (wchar_t c : s + L" ") {
        if (iswspace(c) || c == L'-' || c == L'\u2013' || c == L'\u2014' || c == L'/') { w = plain(w); if (!w.empty()) v.push_back(w); w.clear(); }
        else w += c;
    }
    return v;
}

// A stream that the recognizer reads while the microphone fills it. A read waits until there is enough audio.
class Pipe : public IStream {
    std::atomic<ULONG> refs{1}; std::mutex m; std::condition_variable cv; std::deque<BYTE> q; ULONGLONG at = 0; bool closed = false;
public:
    void write(const short* s, size_t n) {
        std::lock_guard<std::mutex> l(m);
        if (q.size() > RATE * 2 * 10) q.clear();      // the recognizer has stopped reading; never let the audio pile up
        q.insert(q.end(), (const BYTE*)s, (const BYTE*)(s + n)); cv.notify_all();
    }
    void close() { std::lock_guard<std::mutex> l(m); closed = true; cv.notify_all(); }
    HRESULT __stdcall QueryInterface(REFIID i, void** p) override {
        if (i == __uuidof(IUnknown) || i == __uuidof(ISequentialStream) || i == __uuidof(IStream)) { *p = static_cast<IStream*>(this); AddRef(); return S_OK; }
        *p = nullptr; return E_NOINTERFACE;
    }
    ULONG __stdcall AddRef() override { return ++refs; }
    ULONG __stdcall Release() override { ULONG r = --refs; if (!r) delete this; return r; }
    HRESULT __stdcall Read(void* p, ULONG n, ULONG* got) override {
        std::unique_lock<std::mutex> l(m); cv.wait(l, [&] { return closed || q.size() >= n; });
        ULONG k = (ULONG)std::min<size_t>(n, q.size()); std::copy(q.begin(), q.begin() + k, (BYTE*)p); q.erase(q.begin(), q.begin() + k); at += k;
        if (got) *got = k;
        return k == n ? S_OK : S_FALSE;
    }
    HRESULT __stdcall Seek(LARGE_INTEGER d, DWORD from, ULARGE_INTEGER* now) override {
        std::lock_guard<std::mutex> l(m);
        if ((from == STREAM_SEEK_CUR && d.QuadPart) || (from == STREAM_SEEK_SET && (ULONGLONG)d.QuadPart != at) || from == STREAM_SEEK_END) return E_NOTIMPL;
        if (now) now->QuadPart = at;
        return S_OK;
    }
    HRESULT __stdcall Stat(STATSTG* s, DWORD) override { *s = {}; s->type = STGTY_STREAM; return S_OK; }
    HRESULT __stdcall Write(const void*, ULONG, ULONG*) override { return E_NOTIMPL; }
    HRESULT __stdcall SetSize(ULARGE_INTEGER) override { return E_NOTIMPL; }
    HRESULT __stdcall CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return E_NOTIMPL; }
    HRESULT __stdcall Commit(DWORD) override { return E_NOTIMPL; }
    HRESULT __stdcall Revert() override { return E_NOTIMPL; }
    HRESULT __stdcall LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT __stdcall UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT __stdcall Clone(IStream**) override { return E_NOTIMPL; }
};

struct Heard { std::vector<std::wstring> words; bool final = false; float confidence = 0; };

class Listener {
    ComPtr<ISpRecognizer> rec; ComPtr<ISpRecoContext> ctx; ComPtr<ISpRecoGrammar> grammar; ComPtr<ISpStream> stream;
public:
    Pipe* pipe = nullptr;
    ~Listener() { stop(); }
    // Fails when this PC has no recognizer. The caller then goes by loudness alone.
    HRESULT start() {
        static const GUID waveFormat = {0xC31ADBAE, 0x527F, 0x4FF5, {0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C}};
        WAVEFORMATEX f{WAVE_FORMAT_PCM, 1, RATE, RATE * 2, 2, 16, 0}; HRESULT hr; pipe = new Pipe;
        if (FAILED(hr = CoCreateInstance(__uuidof(SpInprocRecognizer), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&rec)))) return hr;
        if (FAILED(hr = rec->SetRecognizer(nullptr))) return hr;
        if (FAILED(hr = CoCreateInstance(__uuidof(SpStream), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&stream)))) return hr;
        if (FAILED(hr = stream->SetBaseStream(pipe, waveFormat, &f))) return hr;
        if (FAILED(hr = rec->SetInput(stream.Get(), TRUE))) return hr;
        if (FAILED(hr = rec->CreateRecoContext(&ctx))) return hr;
        const ULONGLONG events = SPFEI(SPEI_RECOGNITION) | SPFEI(SPEI_HYPOTHESIS) | SPFEI(SPEI_END_SR_STREAM);
        if (FAILED(hr = ctx->SetInterest(events, events)) || FAILED(hr = ctx->SetNotifyWin32Event())) return hr;
        if (FAILED(hr = ctx->CreateGrammar(1, &grammar))) return hr;
        SPSTATEHANDLE s; if (FAILED(hr = grammar->GetRule(L"script", 1, SPRAF_TopLevel | SPRAF_Active | SPRAF_Dynamic, TRUE, &s))) return hr;
        if (FAILED(hr = grammar->AddRuleTransition(s, nullptr, SPRULETRANS_TEXTBUFFER, 1, nullptr)) || FAILED(hr = grammar->Commit(0))) return hr;
        return S_OK;
    }
    // The recognizer only has to tell the script's own words apart, which is a far smaller job than taking dictation.
    HRESULT listenFor(const std::vector<std::wstring>& words) {
        std::wstring t; for (auto& w : words) { if (!t.empty()) t += L' '; t += w; }
        t += L'\0'; t += L'\0'; SPTEXTSELECTIONINFO i{0, (ULONG)t.size(), 0, 0}; HRESULT hr = grammar->SetWordSequenceData(t.data(), (ULONG)t.size(), &i);
        if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"script", nullptr, SPRS_ACTIVE);
        if (SUCCEEDED(hr)) hr = rec->SetRecoState(SPRST_ACTIVE);
        return hr;
    }
    // Waits up to ms for news. Returns false when the audio has ended.
    bool poll(DWORD ms, const std::function<void(const Heard&)>& got) {
        ctx->WaitForNotifyEvent(ms); SPEVENT e; ULONG n; bool on = true;
        while (ctx->GetEvents(1, &e, &n) == S_OK && n) {
            if (e.eEventId == SPEI_END_SR_STREAM) on = false;
            if (e.elParamType != SPET_LPARAM_IS_OBJECT) continue;
            ComPtr<ISpRecoResult> r; r.Attach((ISpRecoResult*)e.lParam); SPPHRASE* p = nullptr;
            if (FAILED(r->GetPhrase(&p)) || !p) continue;
            Heard h; h.final = e.eEventId == SPEI_RECOGNITION; h.confidence = p->Rule.SREngineConfidence;
            for (ULONG k = 0; k < p->Rule.ulCountOfElements; k++) if (p->pElements[k].pszDisplayText) for (auto& w : split(p->pElements[k].pszDisplayText)) h.words.push_back(w);
            CoTaskMemFree(p); got(h);
        }
        return on;
    }
    void stop() {
        if (pipe) pipe->close();
        if (rec) rec->SetRecoState(SPRST_INACTIVE_WITH_PURGE);
        grammar.Reset(); ctx.Reset(); rec.Reset(); stream.Reset();
        if (pipe) { pipe->Release(); pipe = nullptr; }
    }
};
}
