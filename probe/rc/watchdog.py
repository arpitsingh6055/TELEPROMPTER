"""Adds a watchdog to any version of teleprompter.cpp: when the window's thread does not come round for a while, it writes down
where that thread is. Usage: watchdog.py in.cpp out.cpp. The lines go to the file named in TELEPROMPTER_STALLS. Release builds
do not contain any of this."""
import sys

WATCHDOG = r'''
// ---------- added by probe/rc/watchdog.py ----------
#include <dbghelp.h>
#pragma comment(lib, "dbghelp")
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
static void stallStart() {
    static wchar_t path[MAX_PATH]; if (!GetEnvironmentVariableW(L"TELEPROMPTER_STALLS", path, MAX_PATH)) return;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &stallThread, 0, FALSE, DUPLICATE_SAME_ACCESS); stallBeat(0);
    std::thread([] {
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS); SymInitialize(GetCurrentProcess(), nullptr, TRUE);
        ULONGLONG seen = 0, before = GetTickCount64(); double cpu = 0; int taken = 0;
        for (;;) {
            Sleep(10); ULONGLONG now = GetTickCount64(), last = stallLast; FILE* f = nullptr;
            if (now - before > 200) if ((f = _wfopen(path, L"a"))) { fprintf(f, "MACHINE the watchdog itself was held up for %llu ms\n", now - before); fclose(f); } before = now;
            if (last != seen) { if (taken) if ((f = _wfopen(path, L"a"))) { fprintf(f, "END of the pause after about %llu ms, the thread used %.0f ms of processor time\n", now - seen, stallCpu() - cpu); fclose(f); } seen = last; taken = 0; cpu = stallCpu(); continue; }
            if (now - last < 350u + 350u * taken || taken == 4) continue;
            DWORD64 pcs[48]; int n = stallStack(pcs, 48); taken++;
            if ((f = _wfopen(path, L"a"))) {
                SymRefreshModuleList(GetCurrentProcess()); fprintf(f, "PAUSE %llu ms so far, message 0x%X, processor time %.0f ms\n", now - last, stallMessage.load(), stallCpu() - cpu);
                for (int i = 0; i < n; i++) {
                    char b[sizeof(SYMBOL_INFO) + 256]{}; auto* s = (SYMBOL_INFO*)b; s->SizeOfStruct = sizeof *s; s->MaxNameLen = 255; DWORD64 d = 0; bool named = SymFromAddr(GetCurrentProcess(), pcs[i], &d, s); IMAGEHLP_MODULE64 m{}; m.SizeOfStruct = sizeof m; SymGetModuleInfo64(GetCurrentProcess(), pcs[i], &m);
                    IMAGEHLP_LINE64 l{}; l.SizeOfStruct = sizeof l; DWORD e = 0; bool line = SymGetLineFromAddr64(GetCurrentProcess(), pcs[i], &e, &l); fprintf(f, "  %s!%s%s%lu\n", m.ModuleName, named ? s->Name : "?", line ? " line " : " +", line ? l.LineNumber : (DWORD)d);
                } fclose(f);
            }
            before = GetTickCount64();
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
s = once(s, "DragAcceptFiles(A.h, TRUE);", "stallStart(); DragAcceptFiles(A.h, TRUE);")
open(sys.argv[2], "w", encoding="utf-8").write(s)
