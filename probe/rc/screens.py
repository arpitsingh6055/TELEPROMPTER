"""Pictures of the window in each situation, for a before and after, and short films of how it moves. Usage: screens.py control.exe
before|after. They go to the log as text, because that is the only way out of some test machines."""
import base64
import io
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *
from PIL import ImageGrab

exe, side = str(Path(sys.argv[1]).resolve()), sys.argv[2]
new = side != "before"
TALK = "# Opening\nGood morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer. [look at the camera]\n# What we tried\nWe moved the most common questions to chat, and gave the phone team more time for the hard ones.\n# What we ask\nWe would like to keep the pilot running until spring, and add one more team."
FONT, OPACITY, SNAP, SETTINGS, SCRIPT, OPENFILE, FRESH, THEME = 2, 3, 7, 90, 89, 91, 40, 31
SEEK, NEXT, FROST, HOTKEYS = 127, 129, 131, 84


def out(name, b):
    t = base64.b64encode(b).decode()
    for i in range(0, len(t), 8000):
        print(f"PIC {side}-{name} {i // 8000}/{(len(t) - 1) // 8000} {t[i:i + 8000]}")
    sys.stdout.flush()


def area(hud):
    r = wintypes.RECT()
    u.GetWindowRect(wintypes.HWND(hud.h), ctypes.byref(r))
    return r.left - 16, r.top - 16, r.right + 16, r.bottom + 16


def point(hud, button):
    p = hud.send(2, button) & 0xFFFFFFFF
    u.SetCursorPos(p & 0xFFFF, p >> 16)


def shot(hud, name, over=None, rest=2.9):
    u.SetCursorPos(4, 900)
    time.sleep(rest)
    if over:
        point(hud, over)
        time.sleep(1)
    b = io.BytesIO()
    ImageGrab.grab(area(hud)).save(b, "PNG")
    out(name, b.getvalue())


def film(hud, name, does, seconds):
    """what the screen shows while does() acts, as a moving picture"""
    import threading
    box, frames, at = area(hud), [], []
    t = threading.Thread(target=does)
    start = time.perf_counter()
    t.start()
    while (now := time.perf_counter() - start) < seconds:
        frames.append(ImageGrab.grab(box).convert("RGB"))
        at.append(now)
    t.join()
    b = io.BytesIO()
    last = at[1:] + [at[-1] + .04]
    frames[0].save(b, "WEBP", save_all=True, append_images=frames[1:], duration=[max(1, round((q - p) * 1000)) for p, q in zip(at, last)], quality=72, method=2, loop=0)
    print(f"FILM {name}: {len(frames)} frames in {seconds} s, {len(b.getvalue())} bytes")
    out("film-" + name, b.getvalue())


def backdrop():
    """a colourful slide behind the window, to show what the glass does with it"""
    code = """
import tkinter
r = tkinter.Tk()
r.overrideredirect(True)
w, h = r.winfo_screenwidth(), r.winfo_screenheight()
r.geometry('%dx%d+0+0' % (w, h))
c = tkinter.Canvas(r, width=w, height=h, highlightthickness=0)
c.pack()
a, b = (246, 226, 214), (150, 176, 214)
for y in range(0, h, 4):
    k = y / h
    c.create_rectangle(0, y, w, y + 4, width=0, fill='#%02x%02x%02x' % tuple(int(p + (q - p) * k) for p, q in zip(a, b)))
c.create_oval(520, -60, 900, 320, width=0, fill='#f2784b')
c.create_oval(30, 170, 330, 470, width=0, fill='#5a4fcf')
c.create_oval(640, 260, 980, 600, width=0, fill='#2fb7a8')
c.create_text(140, 96, anchor='w', text='Answers in minutes, not hours', font=('Segoe UI', 34, 'bold'), fill='#1d2733')
for i, t in enumerate(('Chat takes the simple questions', 'The phone team has time for hard cases', 'One more team from spring')):
    c.create_text(170, 190 + i * 64, anchor='w', text=t, font=('Segoe UI', 24), fill='#1d2733')
r.mainloop()
"""
    p = subprocess.Popen([sys.executable, "-c", code])
    time.sleep(2)
    return p


def go(script, settings):
    return Hud(exe, "--listing", settings=settings, script=script, TELEPROMPTER_NOMIC="1")


def paced(*steps):
    def run():
        for f, wait in steps:
            f()
            time.sleep(wait)
    return run


u.SystemParametersInfoW(0x1043, 0, ctypes.c_void_p(1), 0)      # these machines have animations switched off
DATA.mkdir(exist_ok=True)
(DATA / "settings.ini").unlink(missing_ok=True)
back = backdrop()
hud = go("", None)
shot(hud, "1-first-start")
if new:
    v = hud.ask(24)
    print(f"GLASS {v & 0xFFFFFFFF:#010x}, blurred {hud.ask(26)}")
hud.close()
PLACE = "rect=100 60 800 360\n"
hud = go(TALK, PLACE)
shot(hud, "2-reading")
shot(hud, "3-hover-camera", SNAP)
hud.click(OPACITY); shot(hud, "4-look"); hud.click(OPACITY)
hud.click(SPEED); shot(hud, "5-speed"); hud.click(SPEED)
hud.click(SCRIPT); shot(hud, "6-script")
docs = Path(os.environ["USERPROFILE"]) / "Documents"
docs.mkdir(exist_ok=True)
for n in ("Quarterly report.docx", "Board minutes.pdf", "Speech for Friday.txt"):
    (docs / n).write_text("example")
hud.click(OPENFILE); shot(hud, "7-documents"); hud.click(SCRIPT); hud.click(SCRIPT)
hud.click(SETTINGS); shot(hud, "8-settings"); hud.click(SETTINGS)
if new:
    hud.click(FONT); shot(hud, "8b-text"); hud.click(FONT)
    shot(hud, "8c-seek", SEEK)
    hud.click(NEXT); hud.click(PLAY); shot(hud, "8d-playing", rest=3.4); hud.click(PLAY)
    for i, n in ((THEME + 1, "black"), (THEME + 2, "ocean"), (THEME + 3, "sakura"), (FROST, "frost")):
        hud.click(OPACITY); hud.click(i); hud.click(OPACITY); shot(hud, "theme-" + n, rest=2.6)
        if n == "frost":
            hud.click(SCRIPT); shot(hud, "theme-frost-script", rest=1); hud.click(SCRIPT)
            hud.click(SETTINGS); shot(hud, "theme-frost-settings", rest=1); hud.click(SETTINGS)
    hud.click(OPACITY); hud.click(THEME); hud.click(OPACITY)
    c = hud.click
    film(hud, "panels", paced((lambda: time.sleep(.2), 0), (lambda: c(SCRIPT), .8), (lambda: c(FONT), .6), (lambda: c(OPACITY), .6), (lambda: c(SPEED), .6), (lambda: c(SETTINGS), .8), (lambda: c(HOTKEYS), .5), (lambda: c(HOTKEYS), .4), (lambda: c(SETTINGS), .5)), 8.4)
    film(hud, "themes", paced((lambda: c(OPACITY), .4), (lambda: c(THEME + 2), .8), (lambda: c(THEME + 3), .8), (lambda: c(FROST), .8), (lambda: c(THEME), .8), (lambda: c(OPACITY), .4)), 6.6)
    film(hud, "play", paced((lambda: c(PLAY), .1), (lambda: u.SetCursorPos(4, 900), 2.6), (lambda: c(PLAY), .5), (lambda: c(RESET), 1.0)), 5.4)
hud.close()
if new:
    hud = go(TALK, PLACE.replace("360", "300"))
    hud.click(SPEED); hud.click(25); hud.click(SPEED)
    film(hud, "countdown", paced((lambda: hud.click(PLAY), 0), (lambda: u.SetCursorPos(4, 900), 3.4)), 4); hud.click(PLAY)
    hud.click(RESET)
    hud.click(WRITE); shot(hud, "a-write"); hud.click(FRESH); shot(hud, "b-outlines"); hud.close()
hud = go("# Answers in minutes\n- Chat took the simple questions\n- Phone team has time for hard cases\n- Ask for one more team", PLACE)
hud.click(PLAY); shot(hud, "9-points-playing")
hud.close()
back.kill()
