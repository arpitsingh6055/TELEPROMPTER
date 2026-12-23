"""Pictures of the button at the top in each of its states, over a page with text. Usage: band.py control.exe. They go to the log as text, like those of screens.py."""
import base64
import io
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *
from PIL import ImageGrab

exe = str(Path(sys.argv[1]).resolve())
TALK = "# Opening\nGood morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer. [look at the camera]\n# What we tried\nWe moved the most common questions to chat, and gave the phone team more time for the hard ones.\n# What we ask\nOne more team from spring.\n"
PLAY, WRITE, SETTINGS, ZOOM, HUSH, OPENLY = 5, 35, 90, 130, 195, 196
PAGE = """
import tkinter
r = tkinter.Tk(); r.overrideredirect(True); w, h = r.winfo_screenwidth(), r.winfo_screenheight(); r.geometry('%dx%d+0+0' % (w, h))
c = tkinter.Canvas(r, width=w, height=h, highlightthickness=0, bg='#eef1f6'); c.pack()
c.create_oval(900, -60, 1500, 420, width=0, fill='#f2784b'); c.create_oval(260, 330, 640, 730, width=0, fill='#5a4fcf')
c.create_text(470, 120, anchor='w', text='Answers in minutes, not hours', font=('Segoe UI', 34, 'bold'), fill='#1d2733')
r.mainloop()
"""


def shot(hud, name, rest=1.2, whole=False):
    u.SetCursorPos(4, 700)
    time.sleep(rest)
    r = wintypes.RECT()
    u.GetWindowRect(wintypes.HWND(hud.h), ctypes.byref(r))
    b = io.BytesIO()
    ImageGrab.grab(None if whole else (r.left - 16, r.top - 16, r.right + 16, r.bottom + 16)).save(b, "PNG")
    t = base64.b64encode(b.getvalue()).decode()
    for i in range(0, len(t), 8000):
        print(f"PIC after-{name} {i // 8000}/{(len(t) - 1) // 8000} {t[i:i + 8000]}")
    sys.stdout.flush()


def facts(hud, name):
    h = wintypes.HWND(hud.h)
    a = wintypes.DWORD()
    u.GetWindowDisplayAffinity(h, ctypes.byref(a))
    print(f"FACT {name}: state {hud.send(24):#x}, affinity {a.value:#x}, style {u.GetWindowLongPtrW(h, -16) & 0xFFFFFFFF:#x}, exstyle {u.GetWindowLongPtrW(h, -20) & 0xFFFFFFFF:#x}, minimized {u.IsIconic(h)}, maximized {u.IsZoomed(h)}")


def go(size, paper):
    return Hud(exe, "--listing", settings=f"rect=60 40 {size}\npaper={paper}\ncountdown=0\n", script=TALK, TELEPROMPTER_NOMIC="1", TELEPROMPTER_NOSIGNS="1")


u.SystemParametersInfoW(0x1043, 0, ctypes.c_void_p(1), 0)
page = subprocess.Popen([sys.executable, "-c", PAGE])
time.sleep(2)
for paper, name in ((4, "light"), (0, "dark")):
    hud = go("1040 640", paper)
    shot(hud, name + "-hidden", 2.5)
    hud.click(OPENLY); facts(hud, "normal"); shot(hud, name + "-normal", 2)
    if paper == 4:
        hud.click(ZOOM); facts(hud, "maximized"); shot(hud, "maximized", whole=True); hud.click(ZOOM); facts(hud, "restored")
        hud.click(9); time.sleep(.5); facts(hud, "minimized"); shot(hud, "taskbar", whole=True); u.ShowWindow(wintypes.HWND(hud.h), 9); time.sleep(.5); facts(hud, "back")
        u.ShowWindow(wintypes.HWND(hud.h), 6); time.sleep(.4)
    u.SendMessageW(wintypes.HWND(hud.h), 0x8000 + 24, 1, 1); time.sleep(.3); facts(hud, "after a call"); shot(hud, name + "-by-itself")
    hud.click(PLAY); shot(hud, name + "-playing", 2.5); hud.click(OPENLY); shot(hud, name + "-asks", .8); hud.click(PLAY)
    if paper == 4:
        hud.click(WRITE); shot(hud, "write")
    hud.close()
hud = go("700 308", 4)
shot(hud, "low-hidden", 2.5); hud.click(OPENLY); shot(hud, "low-normal", 2); hud.close()
page.kill()
