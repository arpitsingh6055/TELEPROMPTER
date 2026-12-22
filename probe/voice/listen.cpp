// What does the recognizer that ships with Windows make of real and synthetic speech, given only the script?
// listen.exe audio.wav script.txt   plays the file into the app's own Listener at the speed of speech and prints what it hears.
#define NOMINMAX
#include "../../app/voice.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <thread>
int wmain(int c, wchar_t** v) {
    if (c < 3) return 2;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::ifstream a(v[1], std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(a)), {}); std::wifstream s(v[2]); std::wstringstream t; t << s.rdbuf();
    auto words = voice::split(t.str()); const short* pcm = (const short*)(b.data() + 44); size_t n = (b.size() - 44) / 2;
    voice::Listener l; HRESULT hr = l.start(); if (SUCCEEDED(hr)) hr = l.listenFor(words);
    printf("## %ls: %.1f s, %zu words, start 0x%08lX\n", v[1], n / 16000., words.size(), hr); if (FAILED(hr)) return 1;
    auto t0 = std::chrono::steady_clock::now(); auto now = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    std::thread feed([&] { for (size_t i = 0; i < n; i += 320) { l.pipe->write(pcm + i, std::min<size_t>(320, n - i)); std::this_thread::sleep_until(t0 + std::chrono::milliseconds((i / 320 + 1) * 20)); } l.pipe->close(); });
    while (l.poll(100, [&](const voice::Heard& h) { printf("%6.2f %s %.2f ", now(), h.final ? "FINAL" : "guess", h.confidence); for (auto& w : h.words) printf(" %ls", w.c_str()); printf("\n"); fflush(stdout); }) && now() < n / 16000. + 5) {}
    feed.join(); return 0;
}
