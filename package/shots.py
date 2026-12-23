"""Takes the Store pictures on a test machine. The app cannot be captured, so control.exe, the test build of the same source,
draws the same window with protection off (--listing). The slide behind it is an example made here."""
import ctypes
import os
import random
import subprocess
import sys
import time
import tkinter
from ctypes import wintypes
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageGrab, ImageTk

u = ctypes.windll.user32
u.SetProcessDpiAwarenessContext.argtypes = [ctypes.c_void_p]
u.SetProcessDpiAwarenessContext(-4)
u.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
u.SendMessageW.restype = ctypes.c_ssize_t
u.FindWindowW.restype = wintypes.HWND
u.SetWindowPos.argtypes = [wintypes.HWND, wintypes.HWND] + [ctypes.c_int] * 4 + [wintypes.UINT]
W, H = 1920, 1080
RESET, OPACITY, SPEED, PLAY, VOICE, WRITE, FRESH, MIC, MICOFF = 1, 3, 4, 5, 23, 35, 40, 47, 48
OUT = Path(__file__).parent / "store"
SCRIPT = """# Opening
Good morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer, and what we want to do next. [look at the camera]
# What we tried
We moved the most common questions to chat, and gave the phone team more time for the hard ones. The first two weeks were slow, and then it turned.
# What we ask
We would like to keep the pilot running until spring, and add one more team."""
POINTS = "# Answers in minutes, not hours\n- Chat took the simple questions\nPhone team has time for hard cases\nFirst two weeks were slow, say so\nAsk for one more team"


def resolution():
    class Mode(ctypes.Structure):
        _fields_ = [("name", ctypes.c_wchar * 32), ("ver", ctypes.c_ushort * 2), ("size", ctypes.c_ushort), ("extra", ctypes.c_ushort), ("fields", wintypes.DWORD),
                    ("union", ctypes.c_byte * 16), ("shorts", ctypes.c_short * 5), ("form", ctypes.c_wchar * 32), ("log", ctypes.c_ushort), ("bits", wintypes.DWORD),
                    ("w", wintypes.DWORD), ("h", wintypes.DWORD), ("rest", wintypes.DWORD * 10)]
    m = Mode()
    m.size = ctypes.sizeof(Mode)
    m.w, m.h, m.fields = W, H, 0x80000 | 0x100000
    print("resolution", u.ChangeDisplaySettingsW(ctypes.byref(m), 0), u.GetSystemMetrics(0), u.GetSystemMetrics(1))


def slide():
    im = Image.new("RGB", (W, H), (247, 246, 242))
    d = ImageDraw.Draw(im)
    font = lambda n, bold=False: ImageFont.truetype(r"C:\Windows\Fonts\segoeui%s.ttf" % ("b" if bold else ""), n)
    d.rectangle([0, 0, 26, H], fill=(38, 94, 122))
    d.text((120, 600), "Answers in minutes,\nnot hours", font=font(84, True), fill=(28, 38, 48), spacing=10)
    d.text((124, 860), "Customer support pilot  ·  example slide", font=font(34), fill=(96, 106, 116))
    for i, (h, c) in enumerate([(400, (176, 190, 198)), (310, (142, 170, 184)), (190, (90, 140, 164)), (110, (38, 94, 122))]):
        x = 1190 + i * 160
        d.rounded_rectangle([x, 980 - h, x + 112, 980], 10, fill=c)
        d.text((x + 56, 1012), f"Week {i + 1}", font=font(28), fill=(96, 106, 116), anchor="mm")
    return im


def main(exe):
    resolution()
    OUT.mkdir(exist_ok=True)
    root = tkinter.Tk()
    root.overrideredirect(True)
    root.geometry(f"{W}x{H}+0+0")
    root.attributes("-topmost", True)
    pic = ImageTk.PhotoImage(slide())
    tkinter.Label(root, image=pic, bd=0).pack()

    def wait(ms):
        done = tkinter.BooleanVar(root)
        root.after(ms, done.set, True)
        root.wait_variable(done)

    wait(500)
    data = Path(os.environ["LOCALAPPDATA"]) / "Teleprompter"
    data.mkdir(exist_ok=True)
    (data / "settings.ini").write_text("[hud]\nsize=40\nwpm=130\nopacity=86\ncountdown=0\ndesign=2\npaper=4\nrect=430 6 1060 580\n")
    (data / "script.txt").write_text(SCRIPT, encoding="utf-8")
    mics = data / "example-microphones.txt"
    mics.write_text("Headset Microphone (USB Headset)|Video call\nMicrophone Array (Laptop)||1\nMicrophone (Webcam)")
    app = subprocess.Popen([exe, "--listing"], env=dict(os.environ, TELEPROMPTER_TEST="1", TELEPROMPTER_NOMIC="1", TELEPROMPTER_MICS=str(mics)))
    wait(3000)
    h = u.FindWindowW("TeleprompterHud", None)

    def click(button):
        p = u.SendMessageW(h, 0x8002, button, 0) & 0xFFFFFFFF
        assert p, f"button {button} is not on screen"
        u.SetCursorPos(p & 0xFFFF, p >> 16)
        wait(60)
        u.mouse_event(2, 0, 0, 0, 0)
        u.mouse_event(4, 0, 0, 0, 0)
        wait(300)

    def shot(name, talk=False):
        u.SetCursorPos(W - 4, H - 4)
        end = time.time() + 5.2      # until the hint and any message are gone
        loud = 0
        while time.time() < end:
            if talk:
                for _ in range(random.randint(3, 8)):
                    u.SendMessageW(h, 0x8005, 26 + loud + random.randint(0, 5), 0)
                    wait(19)
                loud = random.choice([0, 4, 9, 14])
            else:
                wait(50)
        im = ImageGrab.grab()
        im.save(OUT / f"{name}.png")
        print(name, im.size)

    click(PLAY); shot("1-read"); click(PLAY)
    click(SPEED); click(VOICE); shot("4-follow", True); click(VOICE); click(SPEED)
    click(OPACITY); click(27); click(33); shot("5-look"); click(26); click(31); click(OPACITY)
    click(WRITE); click(FRESH)
    for c in POINTS:
        if c == "\n":
            u.keybd_event(13, 0, 0, 0); u.keybd_event(13, 0, 2, 0)
        else:
            k = u.VkKeyScanW(ctypes.c_wchar(c))
            shift = k >> 8 & 1
            if shift: u.keybd_event(16, 0, 0, 0)
            u.keybd_event(k & 255, 0, 0, 0); u.keybd_event(k & 255, 0, 2, 0)
            if shift: u.keybd_event(16, 0, 2, 0)
        wait(15)
    shot("2-write")
    u.keybd_event(27, 0, 0, 0); u.keybd_event(27, 0, 2, 0)
    wait(400)
    click(RESET)
    shot("3-points")
    click(MIC); shot("6-mic", True); click(MICOFF)
    app.terminate()


main(sys.argv[1])
