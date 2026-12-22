"""Pictures of the window in each situation, for a before and after. Usage: screens.py control.exe before|after. The pictures go
to the log as text, because that is the only way out of some test machines."""
import base64
import io
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *
from PIL import ImageGrab

exe, side = str(Path(sys.argv[1]).resolve()), sys.argv[2]
TALK = "# Opening\nGood morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer. [look at the camera]\n# What we tried\nWe moved the most common questions to chat, and gave the phone team more time for the hard ones."
FONT, OPACITY, SETTINGS, SCRIPT, OPENFILE, FRESH, LOCKED = 2, 3, 90, 89, 91, 40, 8


def shot(hud, name, over=None):
    u.SetCursorPos(4, 900)
    time.sleep(3.2)
    if over:
        p = hud.send(2, over) & 0xFFFFFFFF
        u.SetCursorPos(p & 0xFFFF, p >> 16)
        time.sleep(1)
    r = wintypes.RECT()
    u.GetWindowRect(wintypes.HWND(hud.h), ctypes.byref(r))
    b = io.BytesIO()
    ImageGrab.grab((r.left, r.top, r.right, r.bottom)).save(b, "PNG")
    t = base64.b64encode(b.getvalue()).decode()
    for i in range(0, len(t), 8000):
        print(f"PIC {side}-{name} {t[i:i + 8000]}")


def backdrop():
    """a plain slide behind the window, so that the pictures show the window and not the test machine"""
    p = subprocess.Popen([sys.executable, "-c", "import tkinter\nr=tkinter.Tk()\nr.overrideredirect(True)\nr.configure(bg='#dfe6ea')\nr.geometry('%dx%d+0+0'%(r.winfo_screenwidth(),r.winfo_screenheight()))\nr.mainloop()"])
    time.sleep(2)
    return p


def go(script, settings):
    return Hud(exe, "--listing", settings=settings, script=script, TELEPROMPTER_NOMIC="1")


DATA.mkdir(exist_ok=True)
(DATA / "settings.ini").unlink(missing_ok=True)
back = backdrop()
hud = go("", None)
shot(hud, "1-first-start")
hud.close()
hud = go(TALK, "rect=100 60 760 330\n")
shot(hud, "2-reading")
shot(hud, "3-hover-camera", 7)
hud.click(OPACITY); shot(hud, "4-look"); hud.click(OPACITY)
hud.click(SPEED); shot(hud, "5-speed"); hud.click(SPEED)
if side == "after":
    hud.click(SCRIPT); shot(hud, "6-script")
    docs = Path(os.environ["USERPROFILE"]) / "Documents"
    docs.mkdir(exist_ok=True)
    for i, n in enumerate(("Quarterly report.docx", "Board minutes.pdf", "Speech for Friday.txt")):
        (docs / n).write_text("example")
    hud.click(OPENFILE); shot(hud, "7-documents"); hud.click(SCRIPT); hud.click(SCRIPT)
    hud.click(SETTINGS); shot(hud, "8-settings"); hud.click(SETTINGS)
hud.close()
hud = go("# Answers in minutes\n- Chat took the simple questions\n- Phone team has time for hard cases\n- Ask for one more team", "rect=100 60 760 330\n")
hud.click(PLAY); shot(hud, "9-points-playing")
hud.close()
back.kill()
