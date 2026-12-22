"""Compares two builds of the whole app, one after the other in turns: perf.py before.exe after.exe. Both carry the stopwatch
from instrument.py. Writes perf.json with every sample's percentiles, and a table in perf-results.md."""
import json
import math
import os
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *

ROUNDS = 4
SCRIPT = "\n".join(f"# Section {i}\n- the point number {i} in one sentence [pause here]\n- an example with a few more words in it, so that it wraps on the screen\nA line of plain words to read out between the points. [look up]" for i in range(1, 61))
NAMES = {"d": "build one frame", "p": "present (waits for the display)", "c": "capture self-check", "m": "display check"}


def press(hud, button, done):
    """clicks by message, so that another window in front cannot take the click, and makes sure that it worked"""
    at = 0
    end = time.time() + 5
    while not at and time.time() < end:
        at = hud.send(2, button) & 0xFFFFFFFF
        time.sleep(.05)
    p = wintypes.POINT(at & 0xFFFF, at >> 16)
    u.ScreenToClient(wintypes.HWND(hud.h), ctypes.byref(p))
    for m, k in ((0x201, 1), (0x202, 0)):
        u.SendMessageW(hud.h, m, k, p.x | p.y << 16)
    while not done() and time.time() < end + 2:
        time.sleep(.05)
    assert done(), f"button {button} did nothing"


def play(hud):
    press(hud, PLAY, lambda: hud.send(1) >> 4 & 1)
    time.sleep(7)


def write(hud):
    press(hud, WRITE, lambda: hud.ask(8) & 1)
    for i in range(150):
        hud.send_char("abcde "[i % 6])
        time.sleep(.02)
    time.sleep(1)


def idle(hud):
    time.sleep(7)


SCENES = {"reading, scrolling": (play, "length=10\n"), "writing, 150 keys": (write, ""), "idle": (idle, "")}


def rank(v, p):
    v = sorted(v)
    return v[max(0, math.ceil(p / 100 * len(v)) - 1)]


def main(before, after):
    Hud.send_char = lambda self, c: u.SendMessageW(self.h, 0x102, ord(c), 0)
    data = {}
    for r in range(ROUNDS):
        for name, (scene, settings) in SCENES.items():
            for side, exe in ((("before", before), ("after", after)) if r % 2 == 0 else (("after", after), ("before", before))):
                out = Path(f"perf-{side}.csv").resolve()
                out.unlink(missing_ok=True)
                hud = Hud(exe, settings="rect=60 60 760 330\n" + settings, script=SCRIPT, TELEPROMPTER_NOMIC="1", TELEPROMPTER_PERF=str(out))
                scene(hud)
                hud.close()
                for line in out.read_text().splitlines():
                    k, ms = line.split(",")
                    data.setdefault((name, k), {}).setdefault(side, []).append(float(ms))
    rows, table = [], ["| scene | step | samples before / after | p50 before | p50 after | p95 before | p95 after | p99 before | p99 after |", "| --- | --- | --- | --- | --- | --- | --- | --- | --- |"]
    for (name, k), sides in data.items():
        b, a = sides["before"], sides["after"]
        q = {s: {p: round(rank(v, p), 3) for p in (50, 95, 99)} for s, v in (("before", b), ("after", a))}
        rows.append({"scene": name, "step": NAMES[k], "samples": {"before": len(b), "after": len(a)}, "ms": q})
        table.append(f"| {name} | {NAMES[k]} | {len(b)} / {len(a)} | " + " | ".join(f"{q[s][p]:.3f}" for p in (50, 95, 99) for s in ("before", "after")) + " |")
    Path("perf.json").write_text(json.dumps(rows, indent=1))
    Path("perf-results.md").write_text("## Whole app, version 1.1 before and release candidate after, in ms\n\n" + "\n".join(table) + "\n")
    print("\n".join(table))


main(*sys.argv[1:3])
