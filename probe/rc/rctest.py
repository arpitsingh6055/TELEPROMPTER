"""Release-candidate checks that the older app test does not have: losing the graphics device, window modes, focus, display
changes, diagnostics, clean exit, and what the app does when nobody has asked it for anything.
Usage: rctest.py teleprompter.exe control.exe. control.exe is the same source built with CAPTURE_CONTROL: only that build can
be captured and can be told to lose its device. The rest runs on the release program itself."""
import csv
import ctypes
import hashlib
import json
import subprocess
import sys
import time
import traceback
from ctypes import wintypes as w
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *
from slowdisk import slow_save
from PIL import ImageGrab

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
psapi = ctypes.WinDLL("psapi")
u.GetForegroundWindow.restype = w.HWND
u.GetWindowLongPtrW.restype = ctypes.c_ssize_t
u.GetWindowLongPtrW.argtypes = [w.HWND, ctypes.c_int]
u.SetWindowPos.argtypes = [w.HWND, w.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, w.UINT]
u.GetWindowDisplayAffinity.argtypes = [w.HWND, ctypes.POINTER(w.DWORD)]
u.GetWindowRect.argtypes = [w.HWND, ctypes.POINTER(w.RECT)]
u.SetForegroundWindow.argtypes = [w.HWND]
u.GetDpiForWindow.argtypes = [w.HWND]
u.GetGuiResources.argtypes = [w.HANDLE, w.DWORD]
k32.GetProcessHandleCount.argtypes = [w.HANDLE, ctypes.POINTER(w.DWORD)]
FONT, OPACITY, HIDE, CLOSE, MIRROR, DONE = 2, 3, 9, 10, 21, 36
TOPMOST, HOTKEYS, PAUSE = 83, 84, 85
SCRIPT, SETTINGS, OPENFILE, MODE0, FILE0 = 89, 90, 91, 92, 95
SEEK = 127
PASTE, SLIDES, BODY = 6, 24, 16
TARGET, WRITING, LENGTH = 7, 8, 9
SECRET = "zebrafish"
TEXT = f"# Opening {SECRET}\n- first point [pause]\n- second point\nplain words here [look up]\n" + "\n".join(f"- point number {i} [cue]" for i in range(30))
rows, bad = [], 0


def check(area, what, good, note=""):
    global bad
    good = bool(good)
    bad += not good
    rows.append({"area": area, "check": what, "result": "PASS" if good else "FAIL", "note": str(note)})
    print("PASS" if good else "FAIL", f"[{area}]", what, note, flush=True)


def skip(area, what, why):
    rows.append({"area": area, "check": what, "result": "NOT RUN", "note": why})
    print("NOT RUN", f"[{area}]", what, why, flush=True)


def rect(h):
    r = w.RECT()
    u.GetWindowRect(h, ctypes.byref(r))
    return r.left, r.top, r.right, r.bottom


def affinity(h):
    a = w.DWORD(0)
    u.GetWindowDisplayAffinity(h, ctypes.byref(a))
    return a.value


def alive(hud):
    return hud.p.poll() is None and bool(u.IsWindow(w.HWND(hud.h)))


def shot(hud):
    """the part with the text: without the bar, where the dot blinks, and without the footer"""
    l, t, r, b = rect(hud.h)
    return ImageGrab.grab((l + 20, t + 54, r - 20, b - 62)).convert("RGB")


def amber(im):
    return sum(1 for r, g, b in im.getdata() if r > 170 and 110 < g < 215 and b < 125)


def bright(im):
    return sum(1 for r, g, b in im.getdata() if min(r, g, b) > 190)


def like(a, b):
    """letters come back in the same place: the same amount of amber and of white, within a caret's worth"""
    return abs(amber(a) - amber(b)) <= max(60, amber(a) * .03) and abs(bright(a) - bright(b)) <= max(60, bright(a) * .03)


def lose(hud, how=1, fail=0):
    u.SendMessageW(hud.h, 0x8000 + 20, how, fail)


def frame(hud):
    return hud.send(21, 1) & 0xFFFFFFFF


def until(f, seconds=5.0):
    end = time.time() + seconds
    while time.time() < end:
        if f():
            return True
        time.sleep(.05)
    return bool(f())


def keys(*v):
    for k in v:
        u.keybd_event(k, 0, 0, 0)
    for k in reversed(v):
        u.keybd_event(k, 0, 2, 0)
    time.sleep(.25)


def resources(hud):
    n = w.DWORD(0)
    p = int(hud.p._handle)
    k32.GetProcessHandleCount(p, ctypes.byref(n))
    return {"handles": n.value, "gdi": u.GetGuiResources(p, 0), "user": u.GetGuiResources(p, 1)}


def white_page():
    p = subprocess.Popen([sys.executable, "-c", "import tkinter\nr=tkinter.Tk()\nr.title('rcpage')\nr.configure(bg='#203040')\nr.geometry('%dx%d+0+0'%(r.winfo_screenwidth(),r.winfo_screenheight()))\nr.mainloop()"])
    time.sleep(2)
    return p


def page():
    return u.FindWindowW(None, "rcpage")


def front():
    b = ctypes.create_unicode_buffer(96)
    u.GetClassNameW(w.HWND(u.GetForegroundWindow()), b, 96)
    return b.value


def to_front(h):
    """makes a window the front one. The Windows 11 machine opens its Start menu by itself, which then has the keyboard: close it and ask again"""
    for _ in range(10):
        if front() == "Windows.UI.Core.CoreWindow":
            keys(0x1B)
        u.keybd_event(18, 0, 0, 0)
        u.keybd_event(18, 0, 2, 0)      # Windows lets a program that just got input choose the front window
        u.SetForegroundWindow(h)
        time.sleep(.3)
        if u.GetForegroundWindow() == h:
            return
    print("could not bring the window to the front,", front(), "is there", flush=True)


def new(exe, *args, settings="", script=TEXT, **env):
    return Hud(exe, *args, settings="rect=100 60 820 420\n" + settings, script=script, TELEPROMPTER_NOMIC="1", **env)


def rendering(control):
    a = "2 rendering"
    hud = new(control, "--visible")
    before = shot(hud)
    check(a, "positive control: the test build shows amber and white text", amber(before) > 100 and bright(before) > 100, f"{amber(before)} amber, {bright(before)} white pixels")
    lose(hud)
    time.sleep(.8)
    after = shot(hud)
    check(a, "reading view is the same after the device is lost", alive(hud) and like(before, after), f"amber {amber(before)} to {amber(after)}, white {bright(before)} to {bright(after)}, frame 0x{frame(hud):08X}")
    hud.click(OPACITY)
    hud.click(24 + 4)      # another text colour, which makes new brushes
    hud.click(OPACITY)
    time.sleep(.3)
    before = shot(hud)
    lose(hud)
    time.sleep(.8)
    after = shot(hud)
    check(a, "and after a colour change and a second loss", like(before, after), f"amber {amber(before)} to {amber(after)}, white {bright(before)} to {bright(after)}")
    hud.close()

    hud = new(control, "--visible")
    hud.click(WRITE)
    time.sleep(.5)
    before = shot(hud)
    lose(hud)
    time.sleep(1)
    after = shot(hud)
    before.save("shots/editor-before-loss.png")
    after.save("shots/editor-after-loss.png")
    check(a, "editor is the same after the device is lost", alive(hud) and frame(hud) == 0 and like(before, after), f"amber {amber(before)} to {amber(after)}, white {bright(before)} to {bright(after)}, frame 0x{frame(hud):08X}")
    hud.close()

    for how, name in ((1, "while drawing"), (2, "while resizing")):
        for fail in (1, 2):
            hud = new(control, "--visible")
            before = shot(hud)
            lose(hud, how, fail)
            if how == 2:
                l, t, r, b = rect(hud.h)
                u.SetWindowPos(hud.h, None, 0, 0, r - l + 40, b - t, 0x16)
                u.SetWindowPos(hud.h, None, 0, 0, r - l, b - t, 0x16) if hud.p.poll() is None else None
            time.sleep(6)
            ok = alive(hud)
            after = shot(hud) if ok else None
            check(a, f"device lost {name}, and {fail} attempt(s) to get a new one fail: the app recovers", ok and like(before, after), f"amber {amber(before)} to {amber(after)}, white {bright(before)} to {bright(after)}, size {before.size} to {after.size}, scrolled to {hud.ask(7)}, frame 0x{frame(hud):08X}, failed {hud.send(21, 0)}" if ok else f"the app ended with 0x{(hud.p.poll() or 0) & 0xFFFFFFFF:08X}")
            hud.close()
    hud = new(control, "--visible")
    lose(hud, 1, 50)
    try:
        code = hud.p.wait(15)
    except subprocess.TimeoutExpired:
        code = None
        hud.p.kill()
    check(a, "the device never comes back: the app gives up and closes without a crash", code == 0, f"exit code {code if code is None else hex(code & 0xFFFFFFFF)}")

    hud = new(control, "--visible")
    lose(hud)
    time.sleep(1)
    r0 = resources(hud)
    for _ in range(40):
        lose(hud)
        time.sleep(.12)
    time.sleep(1.5)
    r1 = resources(hud)
    check(a, "40 losses in a row leave no handles behind", alive(hud) and r1["handles"] - r0["handles"] < 40 and r1["gdi"] - r0["gdi"] < 10, f"{r0} to {r1}")
    hud.close()
    hud = new(control)
    time.sleep(1.5)
    lose(hud)
    time.sleep(1.5)
    check(a, "with protection on, it is still on after a loss", affinity(hud.h) == 0x11 and hud.send(1) & 15 == 1, f"affinity {affinity(hud.h):#x}")
    hud.close()


def core(exe):
    a = "3 core"
    hud = new(exe)
    names = {0: "Overlay", 1: "Standard", 2: "Compact"}
    hud.click(SETTINGS)
    for want in (1, 2, 0):
        hud.click(MODE0 + want)
        ex = u.GetWindowLongPtrW(hud.h, -20)
        good = bool(ex & 0x40000) == (want == 1) and bool(ex & 0x80) == (want != 1) and bool(ex & 8) == (want != 1) and bool(ex & 0x08000000) == (want != 1)
        check(a, f"window mode {names[want]}: right styles, {'open to captures' if want == 1 else 'protected'}", good and affinity(hud.h) == (0 if want == 1 else 0x11) and alive(hud), f"exstyle {ex & 0xFFFFFFFF:#x}, affinity {affinity(hud.h):#x}, window {rect(hud.h)}")
        if want == 1:
            to_front(hud.h)
            before = hud.send(1) >> 4 & 1
            keys(0x20)
            check(a, "Standard mode: Space plays and pauses while the window has the keyboard", until(lambda: (hud.send(1) >> 4 & 1) != before, 1), "" if u.GetForegroundWindow() == hud.h else f"the window did not have the keyboard, {front()} had it")
            keys(0x20)
            hud.click(WRITE)
            keys(17, 18, ord("L"))
            check(a, "Standard mode: while writing, Ctrl+Alt+L types and does not lock", hud.ask(WRITING) & 1 and not hud.send(1) >> 5 & 1)
            if hud.send(1) >> 5 & 1:
                keys(17, 18, ord("L"))
            if hud.ask(WRITING) & 1:
                hud.click(DONE)
            hud.click(SETTINGS)
        if want == 2:
            check(a, "leaving Standard mode gives the keyboard back", until(lambda: u.GetForegroundWindow() != hud.h, 2))
    held, worst = slow_save(hud)
    check(a, "a disk that answers 1.5 seconds late does not hold up the window", held and worst < 300, f"settings file held up: {held}, longest answer {worst:.0f} ms")
    check(a, "and the setting is saved", until(lambda: "mirror=1" in ini(), 3))
    hud.click(MIRROR)
    hud.click(SETTINGS)
    hud.click(TOPMOST)
    off = not u.GetWindowLongPtrW(hud.h, -20) & 8
    time.sleep(1.3)
    check(a, "On top can be switched off, and stays off", off and not u.GetWindowLongPtrW(hud.h, -20) & 8)
    hud.click(TOPMOST)
    hud.click(HOTKEYS)
    was = hud.send(1) >> 4 & 1
    keys(17, 18, 0x20)
    check(a, "shortcuts switched off: Ctrl+Alt+Space does nothing", (hud.send(1) >> 4 & 1) == was)
    hud.click(HOTKEYS)
    keys(17, 18, 0x20)
    check(a, "shortcuts switched on again: it plays", (hud.send(1) >> 4 & 1) != was)
    keys(17, 18, 0x20)
    hud.click(SPEED)
    hud.click(WRITE)
    check(a, "Write takes the keyboard", until(lambda: hud.ask(WRITING) & 3 == 3, 2))
    keys(17, 18, ord("H"))
    check(a, "the hide shortcut also works while writing, as in 1.1", hud.send(1) >> 6 & 1)
    if hud.send(1) >> 6 & 1:
        keys(17, 18, ord("H"))
    if hud.ask(WRITING) & 1:
        hud.click(DONE)
    check(a, "Done gives the keyboard back", until(lambda: u.GetForegroundWindow() != hud.h, 2))
    hud.close()
    check(a, "clean exit: code 0, and noted in the settings", hud.p.returncode == 0 and "cleanExit=1" in ini(), f"code {hud.p.returncode}")

    hud = new(exe, settings="mode=1\ntopmost=0\npauseonblur=1\n")
    to_front(hud.h)
    hud.click(PLAY)
    playing = hud.send(1) >> 4 & 1
    to_front(page())
    check(a, "pause on focus loss: playing stops when another window gets the keyboard", playing and until(lambda: not hud.send(1) >> 4 & 1, 2), f"was playing {playing}")
    hud.p.kill()
    hud.p.wait()
    check(a, "a killed app leaves the note that it did not close", "cleanExit=0" in ini())
    out = Path("diag.json").resolve()
    hud = Hud(exe, "--diagnostics", "--export-diagnostics", str(out), settings=None, script=TEXT, TELEPROMPTER_NOMIC="1", TELEPROMPTER_TEST_ID="rc1")
    until(lambda: Path(str(out) + ".csv.sha256").exists(), 5)
    raw = out.read_bytes()
    d = json.loads(raw)
    rowsc = list(csv.DictReader(Path(str(out) + ".csv").open(encoding="utf-8")))
    sums = all(hashlib.sha256(Path(p).read_bytes()).hexdigest() == Path(p + ".sha256").read_text().split()[0] for p in (str(out), str(out) + ".csv"))
    check(a, "after a crash the script is still there, and the diagnostics say so", hud.send(4) > 20 and any(e["category"] == "lifecycle" and e["kind"] == "recovery" for e in d["events"]), [e["category"] for e in d["events"]])
    check(a, "diagnostics: JSON and CSV parse, and both SHA-256 files match", sums and len(rowsc) == len(d["events"]) and d["test_id"] == "rc1", f"{len(rowsc)} events, backend {d['environment']['graphics_backend']}, adapter {d['environment']['dxgi_adapter']}")
    check(a, "diagnostics contain none of the script", SECRET.encode() not in raw and SECRET not in Path(str(out) + ".csv").read_text(encoding="utf-8"))
    hud.close()


def ini():
    return (DATA / "settings.ini").read_text(encoding="utf-8", errors="replace").replace("\0", "")


class DEVMODE(ctypes.Structure):
    _fields_ = [("name", w.WCHAR * 32), ("spec", w.WORD), ("driver", w.WORD), ("size", w.WORD), ("extra", w.WORD), ("fields", w.DWORD),
        ("x", w.LONG), ("y", w.LONG), ("orient", w.DWORD), ("fixed", w.DWORD), ("color", w.SHORT), ("duplex", w.SHORT), ("yres", w.SHORT), ("tt", w.SHORT), ("collate", w.SHORT),
        ("form", w.WCHAR * 32), ("logpix", w.WORD), ("bpp", w.DWORD), ("wide", w.DWORD), ("high", w.DWORD), ("flags", w.DWORD), ("freq", w.DWORD), ("rest", w.DWORD * 8)]


def modes():
    out, d, i = set(), DEVMODE(), 0
    d.size = ctypes.sizeof(d)
    while u.EnumDisplaySettingsW(None, i, ctypes.byref(d)):
        if d.bpp == 32:
            out.add((d.wide, d.high))
        i += 1
    return sorted(out)


def resolution(size):
    d = DEVMODE()
    d.size = ctypes.sizeof(d)
    u.EnumDisplaySettingsW(None, 0xFFFFFFFF, ctypes.byref(d))
    d.wide, d.high = size
    d.fields = 0x180000
    r = u.ChangeDisplaySettingsW(ctypes.byref(d), 0)
    time.sleep(2.5)
    return r


def screen():
    return u.GetSystemMetrics(0), u.GetSystemMetrics(1)


class SCALE(ctypes.Structure):      # what the Settings app sends to change the scale; Windows has no documented call for it
    _fields_ = [("type", ctypes.c_int), ("size", w.UINT), ("low", w.DWORD), ("high", w.LONG), ("id", w.UINT), ("a", ctypes.c_int), ("b", ctypes.c_int), ("c", ctypes.c_int)]


def source():
    """adapter and source of the first active display"""
    n, m = w.UINT(0), w.UINT(0)
    u.GetDisplayConfigBufferSizes(2, ctypes.byref(n), ctypes.byref(m))
    p, q = (ctypes.c_byte * (72 * n.value))(), (ctypes.c_byte * (64 * m.value))()
    if not n.value or u.QueryDisplayConfig(2, ctypes.byref(n), p, ctypes.byref(m), q, None):
        return None
    return w.DWORD.from_buffer(p, 0).value, w.LONG.from_buffer(p, 4).value, w.UINT.from_buffer(p, 8).value


def scale(step):
    """moves the scale by so many steps from the recommended one; returns the error, or None if this machine has nothing to move to"""
    s = source()
    if not s:
        return None
    g = SCALE(-3, 32, *s)
    if u.DisplayConfigGetDeviceInfo(ctypes.byref(g)) or not g.a <= step <= g.c:
        return None
    v = SCALE(-4, 24, *s, step)
    r = u.DisplayConfigSetDeviceInfo(ctypes.byref(v))
    time.sleep(2.5)
    return r


def onscreen(h):
    l, t, r, b = rect(h)
    return l >= 0 and t >= 0 and r <= screen()[0] and b <= screen()[1]


def display(exe, control):
    a = "4 display"
    home, have = screen(), modes()
    others = [m for m in have if m != home and m[0] >= 800 and m[1] >= 600]
    if not others:
        skip(a, "real resolution changes", f"this machine only offers {have}")
    else:
        for prog, args in ((control, ("--visible",)), (exe, ())):
            hud = new(prog, *args)
            name = "test build" if args else "release"
            for size in (others[0], others[-1], home):
                r = resolution(size)
                lit = shot(hud) if args and alive(hud) else None
                check(a, f"{name}: real change to {size[0]}x{size[1]}", r == 0 and screen() == size and alive(hud) and onscreen(hud.h) and (args or affinity(hud.h) == 0x11) and (not lit or (amber(lit) > 50 and bright(lit) > 50)),
                    f"result {r}, window {rect(hud.h)}" + (f", amber {amber(lit)}" if lit else ""))
            hud.close()
    hud = new(exe)
    before = u.GetDpiForWindow(hud.h)
    r = scale(1)
    now = u.GetDpiForWindow(hud.h)
    if r is None or now == before:
        skip(a, "real change of the display scale", f"Windows offers no other scale here (answer {r}, {before} dpi)")
    else:
        check(a, "release: real change of the display scale", r == 0 and alive(hud) and affinity(hud.h) == 0x11 and onscreen(hud.h), f"{before} to {now} dpi, window {rect(hud.h)}")
        scale(0)
        check(a, "release: and back", alive(hud) and u.GetDpiForWindow(hud.h) == before and onscreen(hud.h), f"window {rect(hud.h)}")
    hud.close()
    hud = new(control, "--visible")
    l, t, r2, b = rect(hud.h)
    old = shot(hud)
    for dpi in (144, 192, 96):
        rc = w.RECT(l, t, l + (r2 - l) * dpi // 96, t + (b - t) * dpi // 96)
        mem = remote(hud, rc)
        u.SendMessageW(hud.h, 0x2E0, dpi | dpi << 16, mem)
        time.sleep(.5)
    now = shot(hud)
    check(a, "test build: scale messages for 150, 200 and 100 percent, back to the same picture", alive(hud) and like(old, now), f"amber {amber(old)} to {amber(now)}, white {bright(old)} to {bright(now)}")
    hud.close()
    hud = new(exe)
    for x, y in ((screen()[0] + 500, 100), (-5000, -5000), (100, screen()[1] - 10)):
        u.SetWindowPos(hud.h, None, x, y, 0, 0, 0x15)
        u.PostMessageW(hud.h, 0x7E, 32, screen()[0] | screen()[1] << 16)
        time.sleep(.5)
        check(a, f"window left at {x},{y} comes back on a display change", onscreen(hud.h), rect(hud.h))
    hud.close()
    skip(a, "moving between two monitors", "these machines have one display")
    skip(a, "sleep and resume", "virtual machines here cannot sleep; losing the graphics device, which sleep can cause, is tested above")
    skip(a, "going into and out of a remote session", "nothing here can start one")


def remote(hud, rc):
    """WM_DPICHANGED carries an address, so the rectangle has to be in the app's own memory"""
    k32.VirtualAllocEx.restype = ctypes.c_void_p
    k32.VirtualAllocEx.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_size_t, w.DWORD, w.DWORD]
    k32.WriteProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]
    p = int(hud.p._handle)
    m = k32.VirtualAllocEx(p, None, 64, 0x3000, 4)
    assert m and k32.WriteProcessMemory(p, m, ctypes.byref(rc), ctypes.sizeof(rc), None)
    return m


def loaded(pid):
    r = subprocess.run(["powershell", "-NoProfile", "-Command", f"(Get-Process -Id {pid}).Modules.ModuleName"], capture_output=True, text=True)
    return {m.strip().lower() for m in r.stdout.splitlines() if m.strip()}


def sockets(pid):
    r = subprocess.run(["netstat", "-ano"], capture_output=True, text=True)
    return sum(1 for line in r.stdout.splitlines() if line.split() and line.split()[-1] == str(pid))


def assistant(exe, root):
    a = "7 assistant"
    code = (root / "app" / "teleprompter.cpp").read_text(encoding="utf-8")
    uses = [line.strip() for line in code.splitlines() if "assistant" in line.lower() and not line.strip().startswith("//")]
    check(a, "the app only holds the assistant's settings; no line reads or changes them", len(uses) == 2, uses)
    head = (root / "app" / "assistant_iface.h").read_text(encoding="utf-8")
    check(a, "every permission starts off", all(t in head for t in ("bool enabled = false", "HWND consentedTargetHwnd = nullptr", "bool allowMicrophone = false", "bool allowCloudNetwork = false", "ModelBackend backend = ModelBackend::Disabled", "captureIntervalMs = 0")))
    # a first start with no settings and no test switches, as a user has it
    for f in ("settings.ini",):
        (DATA / f).unlink(missing_ok=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith("TELEPROMPTER")}
    p = subprocess.Popen([exe], env=env)
    time.sleep(3)
    most, seen = 0, set()
    for _ in range(12):
        most = max(most, sockets(p.pid))
        seen |= loaded(p.pid)
        time.sleep(1)
    check(a, "first start, left alone: no TCP or UDP endpoint", p.poll() is None and most == 0, f"most at once {most}")
    net = sorted(seen & {"winhttp.dll", "wininet.dll", "ws2_32.dll", "dnsapi.dll", "mswsock.dll", "webio.dll"})
    check(a, "no network library is loaded", not net, net)
    sound = sorted(seen & {"audioses.dll", "mmdevapi.dll", "sapi.dll", "sapi_onecore.dll"})
    check(a, "no microphone or speech library is loaded", not sound, sound)
    grab = sorted(seen & {"graphicscapture.dll", "windows.media.ocr.dll", "windows.ai.machinelearning.dll", "onnxruntime.dll", "directml.dll"})
    check(a, "no screen-capture, text-recognition or model library is loaded", not grab, f"{grab}, {len(seen)} modules seen")
    h = u.FindWindowW("TeleprompterHud", None)
    u.PostMessageW(h, 0x10, 0, 0)
    p.wait(6)
    hud = Hud(exe, settings=None, script=TEXT)
    check(a, "microphone and Follow my voice are off on a first start", hud.says() == "off" and not hud.ask(2) & 1)
    hud.close()


def ease(exe):
    """each situation the way someone meets it for the first time: is the next step on screen, and does it work"""
    a = "8 ease of use"
    locked, hidden = (lambda: hud.send(1) >> 5 & 1), (lambda: hud.send(1) >> 6 & 1)
    (DATA / "settings.ini").unlink(missing_ok=True)
    docs = Path(os.environ["USERPROFILE"]) / "Documents"
    docs.mkdir(exist_ok=True)
    (docs / "Quarterly report.txt").write_text("The report in plain text, " + "word " * 295, encoding="utf-8")
    hud = Hud(exe, settings=None, script="")
    check(a, "first start: Choose your file, Paste and Write are offered right away", all(hud.has(i) for i in (OPENFILE, PASTE, WRITE)))
    check(a, "a document: the newest ones are listed inside the protected window", until(lambda: hud.has(FILE0), 5) and affinity(hud.h) == 0x11)
    hud.click(FILE0)
    check(a, "a document: one click loads it and makes room for the words", until(lambda: hud.send(4) == 300, 5) and not hud.has(FILE0) and not hud.has(OPENFILE), f"{hud.send(4)} words")
    hud.click(SCRIPT)
    hud.click(PLAY)
    check(a, "Play closes the choices, so that the words are free", hud.send(1) >> 4 & 1 and not hud.has(OPENFILE))
    hud.click(PLAY)
    hud.click(SCRIPT)
    keys(17, 18, ord("N"))
    time.sleep(1)
    check(a, "PowerPoint without an open deck: the list of decks is offered", until(lambda: hud.ask(2) >> 1 & 1 and not hud.has(SLIDES), 5) and affinity(hud.h) == 0x11)
    hud.click(SCRIPT)      # closes the list of decks
    hud.click(SCRIPT)
    hud.click(SLIDES)
    check(a, "and that brings the own script back", not hud.ask(2) >> 1 & 1 and hud.send(4) == 300)
    hud.click(HIDE)
    early = hidden()
    check(a, "the first Hide says how to get the window back before it goes", not early and until(hidden, 4))
    keys(17, 18, ord("H"))
    check(a, "and that shortcut brings it back", until(lambda: not hidden(), 1))
    hud.click(HIDE)
    check(a, "the next Hide is immediate", hidden())
    keys(17, 18, ord("H"))
    hud.click(SETTINGS)
    hud.click(HOTKEYS)
    hud.click(LOCK)
    was = locked()
    keys(17, 18, ord("L"))
    check(a, "shortcuts switched off: a locked window still unlocks with Ctrl+Alt+L", was and not locked())
    hud.click(HIDE)
    was = hidden()
    keys(17, 18, ord("H"))
    check(a, "shortcuts switched off: a hidden window still comes back with Ctrl+Alt+H", was and not hidden())
    keys(17, 18, ord("L"))
    check(a, "otherwise they stay off", not locked())
    mine = u.RegisterHotKey(None, 1, 3, ord("L"))
    hud.click(LOCK)
    check(a, "another app has Ctrl+Alt+L: the window does not lock itself in", mine and not locked())
    u.UnregisterHotKey(None, 1)
    w_, h_ = rect(hud.h)[2] - rect(hud.h)[0], rect(hud.h)[3] - rect(hud.h)[1]
    u.SetWindowPos(hud.h, None, 60, 60, u.GetDpiForWindow(hud.h) * 700 // 96, u.GetDpiForWindow(hud.h) * 270 // 96, 4)
    time.sleep(.3)
    left, top, right, bottom = rect(hud.h)
    for name, panel, ids in (("the bar", None, (SCRIPT, WRITE, FONT, OPACITY, SPEED, PLAY, RESET, SETTINGS, 7, LOCK, HIDE, CLOSE, SEEK, SEEK + 1, SEEK + 2, SEEK + 3)), ("File", SCRIPT, (OPENFILE, PASTE, WRITE)), ("Text", FONT, (18, 19, 20)), ("Look", OPACITY, (26, 30, 31, 34, SEEK + 4, MIRROR, 22)), ("Speed", SPEED, (VOICE, 25)), ("Settings", SETTINGS, (MODE0, MODE0 + 1, MODE0 + 2, TOPMOST, HOTKEYS, PAUSE, 86, 87, 88))):
        if panel:
            hud.click(panel)
        at = {i: hud.send(2, i) & 0xFFFFFFFF for i in ids}
        inside = all(p and left + 8 < (p & 0xFFFF) < right - 8 and top < (p >> 16) < bottom - 8 for p in at.values())
        apart = len({p for p in at.values()}) == len(at)
        check(a, f"smallest window: everything in {name} is on screen", inside and apart, "" if inside else {i: (p & 0xFFFF, p >> 16) for i, p in at.items()})
    hud.close()
    (docs / "Quarterly report.txt").unlink()
    player(exe)
    sizes(exe)


def player(exe):
    """the player under the text, the window buttons, the themes and the movement"""
    a = "9 controls"
    text = "".join(f"# Part {i}\n" + "Words to read out loud in this part. " * 30 + "\n" for i in range(1, 5))
    u.SystemParametersInfoW(0x1043, 0, ctypes.c_void_p(1), 0)      # these machines have animations switched off
    hud = Hud(exe, settings="rect=100 60 800 420\n", script=text, TELEPROMPTER_NOMIC="1")
    at = lambda: hud.ask(7)
    hud.click(SEEK + 2)
    first = at()
    hud.click(SEEK + 2)
    second = at()
    hud.click(SEEK + 1)
    check(a, "next and previous go from section to section", 0 < first < second and at() == first, f"{first}, {second}, back to {at()}")
    hud.click(SEEK)
    half = at()
    check(a, "a press in the middle of the progress line goes to the middle", second < half * 2 and abs(half - second) < half * .5, f"{half} px")
    x, y = (p := hud.send(2, SEEK) & 0xFFFFFFFF) & 0xFFFF, p >> 16
    u.SetCursorPos(x, y); time.sleep(.1); u.mouse_event(2, 0, 0, 0, 0)
    for i in range(1, 9):
        u.SetCursorPos(x - 40 * i, y); time.sleep(.02)
    u.mouse_event(4, 0, 0, 0, 0); time.sleep(.2)
    check(a, "dragging along it scrolls", at() < half * .5, f"{half} to {at()} px")
    high = lambda: rect(hud.h)[3] - rect(hud.h)[1]
    was = high()
    hud.click(SEEK + 3)
    small = high()
    hud.click(SEEK + 3)
    check(a, "the green button makes the window low, and brings the size back", small < was and high() == was and affinity(hud.h) == 0x11, f"{was}, {small}, {high()} px")
    hud.click(OPACITY)
    hud.click(SEEK + 4)
    hud.click(OPACITY)
    moved = hud.ask(25)
    check(a, "the controls move", moved)
    check(a, "everything comes to rest, so that nothing is drawn while nothing happens", until(lambda: not hud.ask(25), 4))
    # Counted in processor cycles. The usual process times count whole clock ticks of 16 ms, and a timer always wakes on a tick, so they
    # gave 0 ms on one system and 170 ms on another for the same work.
    k32.QueryProcessCycleTime.argtypes = [w.HANDLE, ctypes.c_void_p]
    k32.QueryThreadCycleTime.argtypes = [w.HANDLE, ctypes.c_void_p]
    k32.GetCurrentThread.restype = w.HANDLE
    def cycles(ask, handle):
        n = ctypes.c_uint64()
        assert ask(handle, ctypes.byref(n))
        return n.value
    def speed():      # cycles in one millisecond of work, from a thread that does nothing else
        c0, t0 = cycles(k32.QueryThreadCycleTime, k32.GetCurrentThread()), time.perf_counter()
        while time.perf_counter() - t0 < .1:
            pass
        return (cycles(k32.QueryThreadCycleTime, k32.GetCurrentThread()) - c0) / (time.perf_counter() - t0) / 1000
    per_ms = max(speed() for _ in range(5))
    used = lambda: cycles(k32.QueryProcessCycleTime, int(hud.p._handle)) / per_ms
    u.SetCursorPos(4, 900)
    time.sleep(1)
    t0 = used()
    time.sleep(4)
    ms = used() - t0
    check(a, "at rest it needs under 3 percent of one processor", ms < 120, f"{ms:.0f} ms in 4 s")
    hud.close()
    hud = Hud(exe, settings=None, script=text)
    check(a, "the light theme is still there after a restart", hud.ask(2) >> 12 & 15 == 4)
    hud.close()
    u.SystemParametersInfoW(0x1043, 0, None, 0)      # animations off, as in the accessibility settings
    hud = Hud(exe, settings=None, script=text)
    hud.click(SETTINGS)
    check(a, "animations switched off in Windows: the panel is there at once", hud.has(HOTKEYS) and not hud.ask(25))
    hud.close()
    u.SystemParametersInfoW(0x1043, 0, ctypes.c_void_p(1), 0)


def sizes(exe):
    """resizing from every side, and the controls one can use while the script runs"""
    a = "10 size and quick controls"
    text = "# The talk\n" + "\n".join(f"Line number {i} of the talk, long enough to break when the window gets narrow." for i in range(80))
    hud = Hud(exe, settings="rect=60 130 720 360\ndesign=2\n", script=text, TELEPROMPTER_NOMIC="1")
    SMALLER, BIGGER, SLOWER, FASTER, CLEARER, DENSER = range(142, 148)
    playing = lambda: hud.send(1) >> 4 & 1
    def drag(x, y, dx, dy):
        u.SetCursorPos(x, y); time.sleep(.1); u.mouse_event(2, 0, 0, 0, 0); time.sleep(.03)      # no hand leaves the window in the same instant as it presses; then the press can go to the window below
        for i in range(1, 6):
            u.SetCursorPos(x + dx * i // 5, y + dy * i // 5); time.sleep(.03)
        u.mouse_event(4, 0, 0, 0, 0); time.sleep(.3)
    def sides(l, t, r, b):      # where to take hold, for an edge or a corner
        return (l + 3 if "left" in side else r - 4 if "right" in side else (l + r) // 2), (t + 3 if "top" in side else b - 4 if "bottom" in side else (t + b) // 2)
    l, t, r, b = rect(hud.h)
    u.SetWindowPos(hud.h, None, 0, 0, r - l + 40, b - t, 0x16)
    u.SetWindowPos(hud.h, None, 0, 0, r - l, b - t, 0x16)
    check(a, "at the top of the script, a change of size and back moves nothing", hud.ask(7) == 0, f"scrolled to {hud.ask(7)}")
    # at 125 % the smallest window is 875 of the 1024 pixels wide, so the steps are short
    for side in ("left", "top", "right", "bottom", "top left", "top right", "bottom left", "bottom right"):
        l, t, r, b = rect(hud.h)
        dx, dy = (-15 if "left" in side else 15 if "right" in side else 0), (-30 if "top" in side else 30 if "bottom" in side else 0)
        drag(*sides(l, t, r, b), dx, dy)
        want = (l + min(dx, 0), t + min(dy, 0), r + max(dx, 0), b + max(dy, 0))
        check(a, f"dragging the {side} makes the window larger there, and the other sides stay", rect(hud.h) == want, f"{(l, t, r, b)} to {rect(hud.h)}")
    l, t, r, b = rect(hud.h)
    drag(l + 3, (t + b) // 2, 3000, 0)
    check(a, "the left edge cannot be dragged past the smallest size, and the right side stays", rect(hud.h)[2] == r and rect(hud.h)[2] - rect(hud.h)[0] >= 300, rect(hud.h))
    drag(rect(hud.h)[0] + 3, (t + b) // 2, l - rect(hud.h)[0], 0)
    hud.click(SEEK); time.sleep(.3)
    line = hud.ask(31)
    l, t, r, b = rect(hud.h)
    drag(r - 4, (t + b) // 2, -260, 0); drag(l + 3, (t + b) // 2, 60, 0)
    check(a, "the line one is reading stays in place when the window gets narrower", 0 <= line - hud.ask(31) < 60, f"character {line}, then {hud.ask(31)}")
    u.SetWindowPos(hud.h, None, 10, 130, u.GetDpiForWindow(hud.h) * 800 // 96, u.GetDpiForWindow(hud.h) * 360 // 96, 4)      # the control for the glass is there when there is room for it
    time.sleep(.3)
    kept = rect(hud.h)
    size, glass = hud.ask(28), hud.ask(29)
    hud.click(PLAY)
    check(a, "play turns the window to clear glass", until(lambda: hud.ask(30) >= 99, 4))
    line = hud.ask(31)
    for b_ in (BIGGER, BIGGER, DENSER, FASTER, SLOWER, SMALLER, CLEARER, DENSER):
        hud.click(b_)
    check(a, "text size and glass change while the script runs, and it keeps running", playing() and hud.ask(28) == size + 2 and hud.ask(29) > glass, f"text {size} to {hud.ask(28)}, glass {glass} to {hud.ask(29)}")
    check(a, "and the place in the script is kept", 0 <= hud.ask(31) - line + 60 < 400, f"character {line}, then {hud.ask(31)}")
    size, glass = hud.ask(28), hud.ask(29)
    hud.click(PLAY)
    check(a, "pause brings the full window back", until(lambda: hud.ask(30) <= 1, 4))
    x, y = (p := hud.send(2, 7) & 0xFFFFFFFF) & 0xFFFF, p >> 16
    u.SetCursorPos(x, y)
    check(a, "resting the mouse on a button shows what it does", until(lambda: hud.ask(27) > 50, 4))
    u.SetCursorPos(4, 900)
    hud.close()
    hud = Hud(exe, settings=None, script=text, TELEPROMPTER_NOMIC="1")
    check(a, "size, place, text size and glass are the same after a restart", rect(hud.h) == kept and hud.ask(28) == size and hud.ask(29) == glass, f"{kept} and {rect(hud.h)}")
    hud.close()


def kept(exe):
    """the library of scripts, the report after a run, and the list of shortcuts"""
    a = "11 scripts and runs"
    LIBRARY, KEYS, RUN, NEW, PACE, AGAIN, SCRIPT0, DROP0 = 200, 201, 202, 203, 204, 205, 206, 238
    folder = DATA / "scripts"
    files = lambda: {p.read_text(encoding="utf-8") for p in folder.glob("*.txt")}
    playing = lambda: hud.send(1) >> 4 & 1
    words = lambda: hud.send(4)
    def clip(t):
        subprocess.run(["clip"], input=t.encode("utf-16-le"), check=True)
    def listing(n):
        if hud.ask(49) == LIBRARY:
            hud.click(SCRIPT)
        hud.click(SCRIPT)
        until(lambda: hud.has(LIBRARY), 5)
        hud.click(LIBRARY)
        return until(lambda: hud.ask(46) == n, 5)
    first, second = "# First talk\n" + "alpha " * 40, "# Second talk\n" + "beta " * 25
    hud = Hud(exe, settings="rect=100 60 900 520\n", script=first, TELEPROMPTER_NOMIC="1")
    clip(second)
    hud.click(SCRIPT)
    hud.click(PASTE)
    check(a, "a pasted script becomes the open one", until(lambda: words() == 25, 5), f"{words()} words")
    hud.click(SCRIPT)
    check(a, "the script before it is offered under My scripts", until(lambda: hud.has(LIBRARY), 5))
    hud.click(SCRIPT)
    check(a, "the library lists both, once each", listing(2), f"{hud.ask(46)} listed, {len(files())} files")
    check(a, "the names are only in a window that captures leave out", affinity(hud.h) == 0x11)
    hud.click(SCRIPT0 + 1)
    check(a, "one press opens the older one again", until(lambda: words() == 40, 3) and hud.ask(49) == 0, f"{words()} words")
    listing(2)
    hud.click(NEW)
    check(a, "New script opens an empty page and takes the keyboard", until(lambda: hud.ask(WRITING) & 3 == 3 and hud.ask(LENGTH) == 0, 3))
    for c in "HELLO THERE":
        keys(ord(c))
    hud.click(DONE)
    check(a, "what is written there is a third script, and the others are as they were", until(lambda: len(files()) == 3 and {first, second} <= files(), 5), f"{[t[:20] for t in files()]}")
    hud.click(WRITE)
    keys(17, ord("A"))
    clip("Something else altogether")
    keys(17, ord("V"))
    check(a, "pasting over everything in the editor keeps the old text too", until(lambda: len(files()) == 4 and any("ello there" in t.lower() for t in files()), 5), f"{len(files())} files")
    keys(17, ord("Z"))
    until(lambda: hud.ask(LENGTH) == 11, 3)
    keys(35)      # undo selects what was selected, and a letter would take its place
    keys(ord("X"))
    hud.click(DONE)
    check(a, "undo goes back into the script it came from", until(lambda: len(files()) == 4 and "Something else altogether" in files() and words() == 2, 5), f"{len(files())} files, {words()} words")
    listing(4)
    row = next((i for i in range(4) if hud.has(DROP0 + i)), None)
    hud.click(DROP0 + row)
    time.sleep(1)
    early = len(files())
    hud.click(DROP0 + row)
    check(a, "deleting takes two presses", early == 4 and until(lambda: len(files()) == 3, 5), f"{early}, then {len(files())} files")
    hud.close()
    before = files()
    hud = Hud(exe, settings=None, script=None, keep=True, TELEPROMPTER_NOMIC="1")
    hud.click(OPACITY); hud.click(MIRROR); hud.click(MIRROR); hud.click(OPACITY); time.sleep(.6)
    check(a, "a restart goes on in the same file and makes no copy", files() == before, f"{len(before)}, then {len(files())} files")
    for name, panel in (("the scripts", LIBRARY), ("the shortcuts", KEYS)):
        u.SetWindowPos(hud.h, None, 60, 60, u.GetDpiForWindow(hud.h) * 700 // 96, u.GetDpiForWindow(hud.h) * 270 // 96, 4)
        time.sleep(.3)
        if panel == LIBRARY:
            listing(3)
        else:
            hud.click(SETTINGS); hud.click(KEYS)
        left, top, right, bottom = rect(hud.h)
        if panel == LIBRARY and not hud.has(SCRIPT0):      # one row fits, and it is the script that is open: the wheel brings the next
            x, y = [hud.send(2, NEW) >> k & 0xFFFF for k in (0, 16)]
            u.PostMessageW(w.HWND(hud.h), 0x20A, (-120 & 0xFFFF) << 16, (y + u.GetDpiForWindow(hud.h) * 34 // 96) << 16 | x)
            until(lambda: hud.has(SCRIPT0), 3)
        at = [hud.send(2, i) & 0xFFFFFFFF for i in ((NEW, SCRIPT0) if panel == LIBRARY else (KEYS,))]
        check(a, f"smallest window: {name} are on screen", hud.ask(49) == panel and all(p and left < (p & 0xFFFF) < right and top < (p >> 16) < bottom - 60 for p in at), at)
    hud.close()

    talk = "# One\n" + "word " * 20 + "\n# Two\n" + "word " * 30
    hud = Hud(exe, settings="rect=100 60 900 520\nwpm=240\n", script=talk, TELEPROMPTER_NOMIC="1")
    hud.click(PLAY)
    time.sleep(3)
    hud.click(PLAY)
    check(a, "a pause in the middle shows no report", not playing() and hud.ask(49) == 0)
    hud.click(PLAY)
    done = until(lambda: hud.ask(49) == RUN, 25)
    total, pace = hud.ask(47) & 0xFFFF, hud.ask(48)
    check(a, "at the end there is a report", done and not playing())
    check(a, "it has the right time and pace, and both sections", abs(total - words() / 4) <= 2 and hud.ask(47) >> 16 == 3 and abs((pace & 0xFFFF) - 240) <= 15 and not pace >> 16 & 1, f"{total} s for {words()} words at 240 a minute, pace {pace & 0xFFFF}")
    hud.click(AGAIN)
    check(a, "Go again starts from the first line", playing() and hud.ask(49) == 0 and hud.ask(7) < 200, f"at {hud.ask(7)} px")
    hud.click(SEEK)
    done = until(lambda: hud.ask(49) == RUN, 25)
    check(a, "whoever skips a part gets no pace that is not true", not done or (hud.ask(48) >> 16 & 1 and not hud.ask(48) & 0xFFFF), f"report {done}, {hud.ask(48):#x}")
    if hud.ask(49) == RUN:
        hud.click(RUN)
    hud.click(SPEED)
    check(a, "the last run can be seen again from Speed", hud.has(RUN))
    hud.close()


def main(exe, control):
    Path("shots").mkdir(exist_ok=True)
    root = Path(__file__).resolve().parents[2]
    back = white_page()
    to_front(page())
    for name, part in (("2 rendering", lambda: rendering(control)), ("3 core", lambda: core(exe)), ("4 display", lambda: display(exe, control)), ("7 assistant", lambda: assistant(exe, root)), ("8 ease of use", lambda: ease(exe)), ("11 scripts and runs", lambda: kept(exe))):
        try:
            part()
        except Exception as e:
            traceback.print_exc()
            check(name, "this part ran to its end", False, repr(e))
            subprocess.run(["taskkill", "/f", "/im", Path(exe).name, "/im", Path(control).name], capture_output=True)
    back.kill()
    Path("rc-results.json").write_text(json.dumps({"exe_sha256": hashlib.sha256(Path(exe).read_bytes()).hexdigest(), "rows": rows}, indent=1))
    Path("rc-results.md").write_text("## Release-candidate checks\n\n| area | check | result | note |\n| --- | --- | --- | --- |\n" + "".join(f"| {r['area']} | {r['check']} | {r['result']} | {r['note'].replace('|', '/')} |\n" for r in rows), encoding="utf-8")
    print(f"{bad} failed of {len(rows)}")
    sys.exit(1 if bad else 0)


main(sys.argv[1], sys.argv[2])
