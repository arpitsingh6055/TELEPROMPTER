// What does the recognizer that ships with Windows make of real and synthetic speech, given only the script?
// listen.exe audio.wav script.txt   plays the file into the app's own Listener at the speed of speech and prints what it hears.
#define NOMINMAX
#include <cstdio>
#define VOICE_STEP(name) (printf("step %s\n", name), fflush(stdout))
#include "../../app/voice.h"
#include <chrono>
#include <fstream>
#include <sstream>
#include <thread>
int wmain(int c, wchar_t** v) {
    if (c < 3) return 2;
    const bool raw = c > 7 && _wtoi(v[7]);      // without evening out the volume
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::ifstream a(v[1], std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(a)), {}); std::wifstream s(v[2]); std::wstringstream t; t << s.rdbuf();
    auto words = voice::split(t.str()); const short* pcm = (const short*)(b.data() + 44); size_t n = (b.size() - 44) / 2;
    // The microphone runs before the recognizer is ready, and the recognizer waits for sound while it starts.
    voice::ComPtr<voice::Pipe> pipe; pipe.Attach(new voice::Pipe); std::vector<short> silence(320); std::atomic<bool> ready{false}; std::atomic<bool> over{false}, speaking{false};
    auto t0 = std::chrono::steady_clock::now(); auto now = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    std::thread feed([&] {
        auto next = std::chrono::steady_clock::now(); auto wait = [&] { next += std::chrono::milliseconds(20); std::this_thread::sleep_until(next); };
        while (!ready) { pipe->write(silence.data(), 320); wait(); }
        t0 = next; voice::SpeechGate gate; voice::Leveller level; short x[320]; for (size_t i = 0; i + 320 <= n; i += 320) { std::copy(pcm + i, pcm + i + 320, x); speaking = gate.feed(x); if (!raw) level.feed(x, 320, speaking); pipe->write(x, 320); wait(); }
        for (int i = 0; i < 100; i++) { pipe->write(silence.data(), 320); wait(); }
        over = true; pipe->close();
    });
    std::thread([&] { std::this_thread::sleep_for(std::chrono::milliseconds(n / 16 + 25000)); printf("STUCK\n"); fflush(stdout); std::_Exit(3); }).detach();
    voice::Follower f; f.reset(words); int gotFrom = 0, gotTo = 0;
    voice::Listener l; auto give = [&](int at) { gotFrom = std::max(0, at - 25); gotTo = std::min((int)words.size(), at + 110); return l.listenFor({words.begin() + gotFrom, words.begin() + gotTo}); };
    if (c > 4) { l.jump = (float)_wtof(v[3]); l.pause = _wtoi(v[4]); } if (c > 5) { l.dictation = _wtof(v[5]) > 0; l.freely = (float)_wtof(v[5]); } int view = c > 6 ? _wtoi(v[6]) : 0; HRESULT hr = l.start(pipe.Get()); double started = now(); if (SUCCEEDED(hr)) { if (view) give(0); else hr = l.listenFor(words); }
    printf("## %ls: %.1f s, %zu words, start 0x%08lX after %.2f s, listening after %.2f s\n", v[1], n / 16000., words.size(), hr, started, now()); fflush(stdout); if (FAILED(hr)) { ready = true; std::_Exit(1); }
    ready = true;
    while (l.poll(100, [&](const voice::Heard& h) { bool moved = f.hear(h, view ? f.at - 15 : 0, view ? f.at + view : (int)words.size()); printf("%6.2f %s%s %.2f [%d%s]", now(), h.final ? "FINAL" : "guess", h.free ? "*" : " ", h.confidence, f.at, moved ? "+" : ""); for (auto& w : h.words) printf(" %ls", w.c_str()); printf("\n"); fflush(stdout); if (view && gotTo < (int)words.size() && (f.at + view > gotTo || (h.final && f.at - gotFrom > 45))) { give(f.at); printf("%6.2f WORDS %d-%d\n", now(), gotFrom, gotTo); } }) && !over) { int r = l.restarts; l.wake(speaking); if (l.restarts != r) { printf("%6.2f RESTART\n", now()); fflush(stdout); } }
    printf("end\n"); fflush(stdout); feed.join(); std::_Exit(0);
}
