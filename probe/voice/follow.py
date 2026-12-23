"""Plays the talks from speech.py into the test build and compares the reading line with the word being said.

Usage: python follow.py <folder with talks>. The window is the real one: the test reads which words are above the reading line
ten times a second. The time of every sentence is known because the talks were made sentence by sentence."""
import ctypes, json, os, pathlib, statistics, subprocess, sys, threading, time
from ctypes import wintypes
user32 = ctypes.windll.user32; user32.SendMessageTimeoutW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM, wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t)]
NEAR = 12      # words, about one and a half lines at the default size


class App:
    def __init__(self, talk, words):
        env = dict(os.environ, TELEPROMPTER_TEST="1", TELEPROMPTER_WAV=str(talk)); env.update({} if words else {"TELEPROMPTER_NOWORDS": "1"})
        self.process = subprocess.Popen(["control.exe", str(talk.with_suffix(".txt"))], env=env); self.window = None
        for _ in range(200):
            found = []
            @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
            def each(h, _):
                pid = wintypes.DWORD(); user32.GetWindowThreadProcessId(h, ctypes.byref(pid)); name = ctypes.create_unicode_buffer(64); user32.GetClassNameW(h, name, 64)
                if pid.value == self.process.pid and name.value == "TeleprompterHud": found.append(h)
                return True
            user32.EnumWindows(each, 0)
            if found: self.window = found[0]; break
            time.sleep(.05)
        time.sleep(1)

    def send(self, m, w=0):
        r = ctypes.c_size_t(0); user32.SendMessageTimeoutW(self.window, m, w, 0, 0, 5000, ctypes.byref(r)); return ctypes.c_int(r.value & 0xFFFFFFFF).value

    def ask(self, what): return self.send(0x8000 + 6, what)
    def key(self, n): user32.PostMessageW(self.window, 0x312, n, 0)


def truth(marks, t):
    """(word being said, or the last one before a gap; what is going on)"""
    last = 0
    for a, b, first, end in marks:
        if t < a: return last, "gap"
        if t <= b: return (first + (end + 1 - first) * (t - a) / (b - a), "script") if first >= 0 else (last, "off script")
        if first >= 0: last = end + 1
    return last, "gap"


def run(talk, words, results):
    marks = json.loads(talk.with_suffix(".json").read_text()); app = App(talk, words); app.key(12); t0 = time.time()
    while words and not app.ask(16) & 2 and time.time() - t0 < 25: time.sleep(.1)
    ready = time.time() - t0; app.key(1); time.sleep(.3); app.send(0x8000 + 15); rows = []; length = marks[-1][1] + 1
    while True:
        ms = app.send(0x8000 + 15); t = ms / 1000
        if t > length: break
        rows.append((t, app.ask(17), app.ask(14), app.ask(16), app.ask(15))); time.sleep(.1)
    app.process.kill(); results[(talk.stem, words)] = (marks, rows, ready)


home = pathlib.Path(os.environ["LOCALAPPDATA"]) / "Teleprompter"; home.mkdir(exist_ok=True); (home / "settings.ini").write_text("[hud]\ncountdown=0\ndesign=2\n")
results = {}; talks = sorted(p for p in pathlib.Path(sys.argv[1]).glob("*.wav") if p.with_suffix(".json").exists()); jobs = [threading.Thread(target=run, args=(t, w, results)) for t in talks for w in (True, False) if w or not t.stem.startswith("free_")]
half = min(6, os.cpu_count() or 4)      # one app for each processor: more than that measures the machine and not the app
for i in range(0, len(jobs), half):
    for j in jobs[i:i + half]: j.start()
    for j in jobs[i:i + half]: j.join()
bad = 0; print("## Follow my voice\n\n| talk | follows | reading line within %d words of the voice | typical distance | furthest | words moved while off script | recognizer ready after | matches | result |\n| --- | --- | --- | --- | --- | --- | --- | --- | --- |" % NEAR)
for (name, words), (marks, rows, ready) in sorted(results.items()):
    script = [(t, top - truth(marks, t)[0]) for t, top, *_ in rows if truth(marks, t)[1] == "script"]; near = [abs(d) <= NEAR for _, d in script]
    drift = 0
    for a, b, first, _ in marks:
        inside = [r[1] for r in rows if a + .5 < r[0] < b]
        if first < 0 and inside: drift += max(inside) - inside[0]
    share = sum(near) / len(near) if near else 1; hard = "typing" in name; ok = not words or hard or (share >= (.75 if "skip" in name else .65 if "jumps" in name else .9) and drift <= 8); bad += not ok
    print(f"| {name} | {'words' if words else 'loudness'} | {f'{share:.0%}' if near else '-'} | {f'{statistics.median(abs(d) for _, d in script):.0f} words' if near else '-'} | {f'{max((d for _, d in script), key=abs):+.0f} words' if near else '-'} | {drift} | {ready:.1f} s | {rows[-1][4]} | {'for comparison' if not words else 'hard case, no limit set' if hard else 'PASS' if ok else '**FAIL**'} |")
for (name, words), (marks, rows, _) in sorted(results.items()):
    if words: print("TRACE", name, " ".join(f"{t:.0f}:{truth(marks, t)[0]:.0f}/{top}/{at}/{fl}" for t, top, at, fl, _ in rows[::10]))
print("PASSED" if not bad else f"FAILED: {bad}"); sys.exit(bool(bad))
