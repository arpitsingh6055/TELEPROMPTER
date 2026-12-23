"""Adds a watchdog to any version of teleprompter.cpp: when the window's thread does not come round for a while, it writes down
where that thread is. Usage: watchdog.py in.cpp out.cpp. The lines go to the file named in TELEPROMPTER_STALLS. Release builds
do not contain any of this."""
import sys

WATCHDOG = r'''
// ---------- added by probe/rc/watchdog.py ----------
#include <psapi.h>
static std::atomic<ULONGLONG> stallLast{0}; static std::atomic<UINT> stallMessage{0}; static HANDLE stallThread;
static void stallBeat(UINT m) { stallMessage = m; stallLast = GetTickCount64(); }
static int stallStack(DWORD64* pcs, int most) {      // allocates nothing while the thread is stopped: it may hold the heap's lock
    if (SuspendThread(stallThread) == (DWORD)-1) return 0;
    CONTEXT c{}; c.ContextFlags = CONTEXT_FULL; int n = 0;
    if (GetThreadContext(stallThread, &c)) while (n < most) {
#ifdef _M_ARM64
        DWORD64 pc = c.Pc;
#else
        DWORD64 pc = c.Rip;
#endif
        if (!pc) break; pcs[n++] = pc; DWORD64 base = 0, frame = 0; void* data = nullptr;
        if (auto f = RtlLookupFunctionEntry(pc, &base, nullptr)) RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, pc, f, &c, &data, &frame, nullptr);
#ifdef _M_ARM64
        else { if (c.Lr == pc) break; c.Pc = c.Lr; }
#else
        else { c.Rip = *(DWORD64*)c.Rsp; c.Rsp += 8; }
#endif
    }
    ResumeThread(stallThread); return n;
}
static double stallCpu() { FILETIME a, b, k, u; GetThreadTimes(stallThread, &a, &b, &k, &u); auto v = [](FILETIME f) { return ((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) / 1e4; }; return v(k) + v(u); }
static unsigned long stallFaults() { PROCESS_MEMORY_COUNTERS c{}; c.cb = sizeof c; K32GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof c); return c.PageFaultCount; }
static int stallWait(DWORD id) {      // what Windows says the thread is waiting for (KWAIT_REASON); -1: it is running
    static std::vector<BYTE> b(4 << 20); static auto ask = (LONG(WINAPI*)(int, void*, ULONG, ULONG*))GetProcAddress(GetModuleHandleW(L"ntdll"), "NtQuerySystemInformation"); ULONG n = 0;
    if (!ask || ask(5, b.data(), (ULONG)b.size(), &n) < 0) return -2;
    for (BYTE* p = b.data();;) {      // SYSTEM_PROCESS_INFORMATION, 64-bit: 0x100 bytes, then 0x50 for each thread
        ULONG next = *(ULONG*)p, threads = *(ULONG*)(p + 4);
        if (*(ULONGLONG*)(p + 0x50) == GetCurrentProcessId()) for (ULONG i = 0; i < threads; i++) { BYTE* t = p + 0x100 + i * 0x50; if (*(ULONGLONG*)(t + 0x30) == id) return *(ULONG*)(t + 0x44) == 5 ? (int)*(ULONG*)(t + 0x48) : -1; }
        if (!next) return -2; p += next;
    }
}
struct StallShot { ULONGLONG ms; UINT message; double cpu; unsigned long faults; int wait, n; ULONGLONG took; DWORD64 pcs[48]; };
static void stallWrite(FILE* f, const StallShot& s) {      // addresses only: names.py turns them into names later
    fprintf(f, "PAUSE %llu ms so far, message 0x%X, processor time %.0f ms, %lu page faults since the start, wait reason %d, the look took %llu ms\n", s.ms, s.message, s.cpu, s.faults, s.wait, s.took);
    for (int i = 0; i < s.n; i++) {
        HMODULE m = nullptr; wchar_t path[MAX_PATH] = L"?"; if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)s.pcs[i], &m)) GetModuleFileNameW(m, path, MAX_PATH);
        fprintf(f, "  AT %llx %ls\n", s.pcs[i] - (DWORD64)m, path);
    }
}
static void stallStart() {
    static wchar_t path[MAX_PATH]; if (!GetEnvironmentVariableW(L"TELEPROMPTER_STALLS", path, MAX_PATH)) return;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &stallThread, 0, FALSE, DUPLICATE_SAME_ACCESS); stallBeat(0);
    std::thread([] {      // asks Windows for nothing but the time: if this stops too, the whole process stood still
        for (ULONGLONG a = GetTickCount64();;) { Sleep(10); ULONGLONG b = GetTickCount64(); if (b - a > 200) if (FILE* f = _wfopen(path, L"a")) { SYSTEMTIME t; GetLocalTime(&t); fprintf(f, "PROCESS %02d:%02d:%02d the heartbeat in the app was held up for %llu ms, message 0x%X\n", t.wHour, t.wMinute, t.wSecond, b - a, stallMessage.load()); fclose(f); b = GetTickCount64(); } a = b; }
    }).detach();
    std::thread([id = GetCurrentThreadId()] {
        ULONGLONG seen = 0, before = GetTickCount64(); double cpu = 0; static StallShot shots[4]; int taken = 0;
        for (;;) {
            Sleep(10); ULONGLONG now = GetTickCount64(), last = stallLast; FILE* f = nullptr;
            if (now - before > 200) if ((f = _wfopen(path, L"a"))) { fprintf(f, "MACHINE the watchdog itself was held up for %llu ms\n", now - before); fclose(f); } before = now;
            if (last != seen) {
                if (taken) if ((f = _wfopen(path, L"a"))) { double used = stallCpu() - cpu; for (int i = 0; i < taken; i++) stallWrite(f, shots[i]); fprintf(f, "END of the pause after about %llu ms, the thread used %.0f ms of processor time\n", now - seen, used); fclose(f); before = GetTickCount64(); }
                seen = last; taken = 0; cpu = stallCpu(); continue;
            }
            if (taken == 4 || now - last < 250u + 300u * taken) continue;
            auto& s = shots[taken++]; s.ms = now - last; s.message = stallMessage; s.wait = stallWait(id); s.cpu = stallCpu() - cpu; s.n = stallStack(s.pcs, 48); s.faults = stallFaults(); s.took = GetTickCount64() - now; before = GetTickCount64();
        }
    }).detach();
}
'''


def once(text, old, new):
    assert text.count(old) == 1, f"{text.count(old)} times in the source: {old}"
    return text.replace(old, new)


s = open(sys.argv[1], encoding="utf-8").read()
s = once(s, "// ---------- state ----------", WATCHDOG + "\n// ---------- state ----------")
proc = "static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {\n"
s = once(s, proc, proc + "    stallBeat(m);\n")
s = once(s, "QueryPerformanceCounter(&t1); float dt", "stallBeat(0); QueryPerformanceCounter(&t1); float dt")
s = once(s, "protect(); A.dpi = GetDpiForWindow(A.h);", "stallStart(); protect(); A.dpi = GetDpiForWindow(A.h);")
open(sys.argv[2], "w", encoding="utf-8").write(s)
