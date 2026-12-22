"""Adds the same stopwatch to any version of teleprompter.cpp, so that two versions can be compared in the real app.
Usage: instrument.py in.cpp out.cpp. The timed program writes one line for each measurement to the file named in
TELEPROMPTER_PERF when it closes. Release builds do not contain any of this."""
import re
import sys

STOPWATCH = r'''
// ---------- added by probe/rc/instrument.py ----------
struct PerfRow { char what; double ms; }; static std::vector<PerfRow> perfRows;
static double perfNow() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1000.0 / f.QuadPart; }
struct PerfTimer { char what; double t0 = perfNow(); ~PerfTimer() { perfRows.push_back({what, perfNow() - t0}); } };
static void perfSave() { wchar_t p[MAX_PATH]; if (GetEnvironmentVariableW(L"TELEPROMPTER_PERF", p, MAX_PATH)) if (FILE* f = _wfopen(p, L"w")) { for (auto& r : perfRows) fprintf(f, "%c,%.4f\n", r.what, r.ms); fclose(f); } }
'''


def once(text, old, new):
    assert text.count(old) == 1, f"{text.count(old)} times in the source: {old}"
    return text.replace(old, new)


s = open(sys.argv[1], encoding="utf-8").read()
s = once(s, "// ---------- state ----------", STOPWATCH + "\n// ---------- state ----------")
head = next(h for h in ("static void draw() {\n", "static void draw(bool dotOnly = false) {\n") if h in s)      # version 1.1 has the first
s = once(s, head, head + "    const double perfT0 = perfNow();\n")
# d: building the frame up to the end of EndDraw. p: Present, which waits for the display.
s = once(s, "if (SUCCEEDED(hr)) hr = chain->Present(1, 0);", "const double perfT1 = perfNow(); perfRows.push_back({'d', perfT1 - perfT0}); if (SUCCEEDED(hr)) hr = chain->Present(1, 0); perfRows.push_back({'p', perfNow() - perfT1});")
s = once(s, "static void checkCapture() {\n", "static void checkCapture() {\n    PerfTimer perfTimer{'c'};\n")
s = once(s, "static void checkDisplays() {\n", "static void checkDisplays() {\n    PerfTimer perfTimer{'m'};\n")
s, n = re.subn(r"    case WM_DESTROY:", "    case WM_DESTROY: perfSave();", s)
assert n == 1
open(sys.argv[2], "w", encoding="utf-8").write(s)
