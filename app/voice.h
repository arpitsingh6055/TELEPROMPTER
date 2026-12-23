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
#include <cmath>
#include <condition_variable>
#include <cwctype>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include "follower.h"

#ifndef VOICE_STEP
#define VOICE_STEP(name) ((void)0)      // the listening test prints how far the start got
#endif

namespace voice {
using Microsoft::WRL::ComPtr;
constexpr int RATE = 16000;      // samples a second, one channel, 16 bits: what the recognizer wants

inline std::wstring plain(const std::wstring& s) {      // "Don't," and "dont" are the same word
    std::wstring o;
    for (wchar_t c : s) if (iswalnum(c)) o += (wchar_t)towlower(c);
    return o;
}
inline bool between(wchar_t c) { return iswspace(c) || c == L'-' || c == L'/' || c == L'\u2013' || c == L'\u2014'; }
inline void spell(unsigned n, std::vector<std::wstring>& v) {      // 1200 is said "one thousand two hundred"
    static const wchar_t* units[] = {L"zero", L"one", L"two", L"three", L"four", L"five", L"six", L"seven", L"eight", L"nine", L"ten", L"eleven", L"twelve", L"thirteen", L"fourteen", L"fifteen", L"sixteen", L"seventeen", L"eighteen", L"nineteen"}, *tens[] = {L"", L"", L"twenty", L"thirty", L"forty", L"fifty", L"sixty", L"seventy", L"eighty", L"ninety"};
    if (n >= 1000) { spell(n / 1000, v); v.push_back(L"thousand"); if (n %= 1000; !n) return; } if (n >= 100) { v.push_back(units[n / 100]); v.push_back(L"hundred"); if (n %= 100; !n) return; }
    if (n >= 20) { v.push_back(tens[n / 10]); if (n %= 10; !n) return; } v.push_back(units[n]);
}
inline void addWord(const std::wstring& word, std::vector<std::wstring>& v) {      // the way it is said, so that "10" and "ten" are the same
    std::wstring w = plain(word); if (w.empty()) return; const bool percent = word.find(L'%') != std::wstring::npos;
    if (w.size() <= 6 && std::all_of(w.begin(), w.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; }) && word.find(L'.') >= word.find_last_of(L"0123456789")) { unsigned n = (unsigned)_wtoi(w.c_str()); if (((n >= 1100 && n < 2000) || (n >= 2010 && n < 2100)) && word.find(L',') == std::wstring::npos) { spell(n / 100, v); if (n % 100) spell(n % 100, v); else v.push_back(L"hundred"); } else spell(n, v); }      // a year: twenty twenty five
    else v.push_back(w);
    if (percent) v.push_back(L"percent");
}
inline std::vector<std::wstring> split(const std::wstring& s) {
    std::vector<std::wstring> v; std::wstring w;
    for (wchar_t c : s + L" ") {
        if (between(c)) { addWord(w, v); w.clear(); }
        else w += c;
    }
    return v;
}

// Decides whether somebody is speaking. Speech is louder than the room and has a pitch; a fan has no pitch, a key press is too
// short. The room level is the quietest moment of the last seconds, so a steady noise stops counting after a while.
class SpeechGate {
    static constexpr int BLOCK = RATE / 50, LOW = BLOCK / 2, KEEP = 3 * LOW; float past[KEEP] = {}, hp = 0, prev = 0, held = 0; float quiet[8], now = 0; int in = 0, slot = 0, heat = 0, tone = 0, calm = 1000; bool on = false;
public:
    float level = -100, room = -60;
    SpeechGate() { std::fill(quiet, quiet + 8, 0.f); }
    bool speaking() const { return on; }
    bool feed(const short* s) {      // 20 ms
        std::copy(past + LOW, past + KEEP, past); double e = 0; float* o = past + KEEP - LOW;
        for (int i = 0; i < BLOCK; i++) { float x = s[i] / 32768.f; hp = .97f * (hp + x - prev); prev = x; e += hp * hp; if (i & 1) o[i / 2] = (held + hp) / 2; held = hp; }
        level = (float)(10 * std::log10(e / BLOCK + 1e-10));
        now = in ? std::min(now, level) : level; if (++in == 25) { quiet[slot] = now; slot = (slot + 1) % 8; in = 0; }
        room = 0; for (float q : quiet) room = std::min(room, q); room = in ? std::min(room, now) : room; room = std::clamp(room, -75.f, -25.f);
        bool loud = level > room + 9 && level > -62, pitch = false;
        if (loud) {
            float best = 0; for (int lag = RATE / 2 / 400; lag <= RATE / 2 / 75; lag++) { double a = 0, b = 1e-9, c = 1e-9; for (int i = lag; i < KEEP; i++) { a += past[i] * past[i - lag]; b += past[i] * past[i]; c += past[i - lag] * past[i - lag]; } best = std::max(best, (float)(a / std::sqrt(b * c))); }
            pitch = best > .55f;
        }
        heat = (heat << 1 | (int)loud) & 0xFFFFF; tone = (tone << 1 | (int)pitch) & 0xFFFFF;
        auto count = [](int v) { int n = 0; for (; v; v &= v - 1) n++; return n; };
        if (count(tone & 0x3FF) >= 5) { on = true; calm = 0; } else if (on && loud && count(tone) >= 3) calm = 0; else if (++calm > 32) on = false;
        return on;
    }
};

// Brings a quiet voice up to the level that the recognizer expects. Many laptops deliver speech at a tenth of the full level.
// It goes by the loudest moments of the last seconds of speech, turns up slowly and down at once, and never lifts a quiet room.
class Leveller {
    float loud = 0, gain = 1;
public:
    float now() const { return gain; }
    void feed(short* s, int n, bool speaking) {      // 20 ms
        int top = 0; for (int i = 0; i < n; i++) top = std::max(top, std::abs((int)s[i]));
        if (speaking) loud = std::max(top / 32768.f, loud * .998f);      // half after seven seconds
        float want = loud > .001f ? std::clamp(.5f / loud, 1.f, 16.f) : 1.f, was = gain;
        gain = want < gain ? want : gain + (want - gain) * .10f; if (top * gain > 31000) gain = std::max(1.f, 31000.f / top);
        for (int i = 0; i < n; i++) s[i] = (short)std::clamp(s[i] * (was + (gain - was) * std::min(1.f, i / 80.f)), -32768.f, 32767.f);
    }
};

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
    bool ended() { std::lock_guard<std::mutex> l(m); return closed; }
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

class Listener {
    ComPtr<ISpRecognizer> rec; ComPtr<ISpRecoContext> ctx; ComPtr<ISpRecoGrammar> grammar, talk; ComPtr<ISpStream> stream; ComPtr<Pipe> source; ULONGLONG last = 0, voiced = 0;
public:
    int restarts = 0;
    bool dictation = false; float freely = 1;      // also listen for ordinary talk, so that a remark is not taken for the script
    float jump = .005f; int pause = 200;      // how likely a jump is, and the silence in ms that ends a phrase; the best of six pairs tried
    ~Listener() { if (rec) rec->SetRecoState(SPRST_INACTIVE_WITH_PURGE); }      // close the pipe first, or this waits for it
    // Fails when this PC has no recognizer. The caller then goes by loudness alone.
    HRESULT start(Pipe* pipe) {
        source = pipe;
        static const GUID waveFormat = {0xC31ADBAE, 0x527F, 0x4FF5, {0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C}};
        WAVEFORMATEX f{WAVE_FORMAT_PCM, 1, RATE, RATE * 2, 2, 16, 0}; HRESULT hr;
        if (FAILED(hr = CoCreateInstance(__uuidof(SpInprocRecognizer), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&rec)))) return hr;
        VOICE_STEP("created"); if (FAILED(hr = rec->SetRecognizer(nullptr))) return hr;
        VOICE_STEP("recognizer");
        if (FAILED(hr = CoCreateInstance(__uuidof(SpStream), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&stream)))) return hr;
        ComPtr<ISpProperties> settings; if (SUCCEEDED(rec.As(&settings))) {
            settings->SetPropertyNum(L"AdaptationOn", 0);      // or it would keep what it learns about the voice on disk
            settings->SetPropertyNum(L"ResponseSpeed", pause); settings->SetPropertyNum(L"ComplexResponseSpeed", pause);
        }
        if (FAILED(hr = stream->SetBaseStream(pipe, waveFormat, &f))) return hr;
        VOICE_STEP("stream");
        if (FAILED(hr = rec->SetInput(stream.Get(), TRUE))) return hr;
        VOICE_STEP("input");
        if (FAILED(hr = rec->CreateRecoContext(&ctx))) return hr;
        const ULONGLONG events = SPFEI(SPEI_RECOGNITION) | SPFEI(SPEI_HYPOTHESIS) | SPFEI(SPEI_END_SR_STREAM);
        if (FAILED(hr = ctx->SetInterest(events, events)) || FAILED(hr = ctx->SetNotifyWin32Event())) return hr;
        if (FAILED(hr = ctx->CreateGrammar(1, &grammar))) return hr;
        VOICE_STEP("context");
        if (dictation) {
            hr = ctx->CreateGrammar(2, &talk); if (SUCCEEDED(hr)) hr = talk->LoadDictation(nullptr, SPLO_STATIC);
            ComPtr<ISpRecoGrammar2> g; if (SUCCEEDED(hr) && freely != 1 && SUCCEEDED(talk.As(&g))) g->SetDictationWeight(freely);
            if (FAILED(hr)) talk.Reset();
            VOICE_STEP(talk ? "ordinary talk" : "no ordinary talk");
        }
        SPSTATEHANDLE s, m; if (FAILED(hr = grammar->GetRule(L"script", 1, SPRAF_TopLevel | SPRAF_Active | SPRAF_Dynamic, TRUE, &s)) || FAILED(hr = grammar->CreateNewState(s, &m))) return hr;
        if (FAILED(hr = grammar->AddRuleTransition(s, m, SPRULETRANS_TEXTBUFFER, 1, nullptr))) return hr;      // any stretch of the script
        if (FAILED(hr = grammar->AddWordTransition(m, nullptr, nullptr, nullptr, SPWT_LEXICAL, 1, nullptr))) return hr;
        if (jump > 0 && FAILED(hr = grammar->AddWordTransition(m, s, nullptr, nullptr, SPWT_LEXICAL, jump, nullptr))) return hr;      // and then another one, for somebody who skips a part without a pause
        if (FAILED(hr = grammar->Commit(0))) return hr;
        return S_OK;
    }
    // The recognizer only has to tell the script's own words apart, which is a far smaller job than taking dictation.
    HRESULT listenFor(const std::vector<std::wstring>& words) {
        std::wstring t; for (auto& w : words) { if (!t.empty()) t += L' '; t += w; }
        t += L'\0'; t += L'\0'; SPTEXTSELECTIONINFO i{0, (ULONG)t.size(), 0, 0}; HRESULT hr = grammar->SetWordSequenceData(t.data(), (ULONG)t.size(), &i);
        VOICE_STEP("words");
        if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"script", nullptr, SPRS_ACTIVE);
        VOICE_STEP("rule");
        if (SUCCEEDED(hr) && talk) talk->SetDictationState(SPRS_ACTIVE);
        if (SUCCEEDED(hr)) hr = rec->SetRecoState(SPRST_ACTIVE);
        return hr;
    }
    // The recognizer sometimes drops a phrase and then says nothing for as long as the talk goes on without a pause: 36 seconds in
    // one test. After three seconds of speech without a word from it, it starts afresh, which takes it a moment.
    void wake(bool speaking) {
        ULONGLONG now = GetTickCount64(); if (last && speaking) voiced += std::min<ULONGLONG>(now - last, 200); last = now;
        if (voiced > 3000) { voiced = 0; restarts++; rec->SetRecoState(SPRST_INACTIVE_WITH_PURGE); rec->SetRecoState(SPRST_ACTIVE); }
    }
    // Waits up to ms for news. Returns false when the audio has ended.
    bool poll(DWORD ms, const std::function<void(const Heard&)>& got) {
        ctx->WaitForNotifyEvent(ms); SPEVENT e; ULONG n; bool on = true;
        while (ctx->GetEvents(1, &e, &n) == S_OK && n) {
            if (e.eEventId == SPEI_END_SR_STREAM) on = !source->ended();
            if (e.elParamType != SPET_LPARAM_IS_OBJECT) continue;
            ComPtr<ISpRecoResult> r; r.Attach((ISpRecoResult*)e.lParam); SPPHRASE* p = nullptr;
            if (FAILED(r->GetPhrase(&p)) || !p) continue;
            Heard h; h.final = e.eEventId == SPEI_RECOGNITION; h.free = p->ullGrammarID == 2; h.confidence = p->Rule.SREngineConfidence;
            for (ULONG k = 0; k < p->Rule.ulCountOfElements; k++) if (p->pElements[k].pszDisplayText) for (auto& w : split(p->pElements[k].pszDisplayText)) h.words.push_back(w);
            CoTaskMemFree(p); voiced = 0; got(h);
        }
        return on;
    }
};
}
