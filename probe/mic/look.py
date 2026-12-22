"""Pictures of the microphone wave and panel in every state, and a test of the list, with described microphones (see
TELEPROMPTER_MICS). Usage: look.py control.exe"""
import base64
import ctypes
import io
import random
import sys
import time
import subprocess
from ctypes import wintypes
from pathlib import Path
from PIL import Image, ImageGrab
from hud import *

OUT = Path("shots")
OUT.mkdir(exist_ok=True)
FILE = Path("mics.txt").resolve()
A, B, C = "Microphone Array (Intel Smart Sound Technology for Digital Microphones)", "Headset Microphone (Jabra Evolve2 65)", "Microphone (Logitech BRIO)"
fails = 0


def mics(*rows):
    FILE.write_text("\n".join("|".join((*r, "", "", "", "")[:4]) for r in rows), encoding="utf-8")


def check(what, good):
    global fails
    fails += not good
    print("PASS" if good else "FAIL", what, flush=True)


def talk(hud, seconds, loud=26, words=True):
    end, rnd = time.time() + seconds, random.Random(4)
    swing = 0
    while time.time() < end:
        for _ in range(rnd.randint(3, 8)):
            hud.send(5, loud + swing + rnd.randint(0, 5))
            time.sleep(.019)
        swing = rnd.choice([0, 4, 9, 14]) if words else 0


def shot(hud, name):
    r = wintypes.RECT()
    u.GetWindowRect(hud.h, ctypes.byref(r))
    im = ImageGrab.grab((r.left, r.top, r.right, r.bottom)).convert("RGB")
    im.save(OUT / f"{name}.png")
    b = io.BytesIO()
    im.save(b, "JPEG", quality=82)
    t = base64.b64encode(b.getvalue()).decode()
    for i in range(0, len(t), 8000):
        print(f"IMG {name} {t[i:i + 8000]}")
    sys.stdout.flush()


def main(exe):
    back = subprocess.Popen([sys.executable, "-c", "import tkinter\nr = tkinter.Tk()\nr.overrideredirect(True)\nr.geometry('%dx%d+0+0' % (r.winfo_screenwidth(), r.winfo_screenheight()))\nr.configure(bg='#5b7f93')\nr.mainloop()"])
    time.sleep(1.5)
    mics((A, "", "1"), (B, "Zoom"), (C,))
    hud = Hud(exe, "--listing", settings="rect=100 60 860 390\n", TELEPROMPTER_MICS=str(FILE), TELEPROMPTER_NOMIC="1")
    u.SetCursorPos(4, 4)
    check("first run: the wave is off", hud.says() == "off")
    time.sleep(5); shot(hud, "off")
    hud.click(MIC); talk(hud, 1.5); shot(hud, "panel")
    check("automatic picks the microphone the call uses", hud.devices() == (3, 1, 1) and not hud.other())
    check("speech is heard", hud.says() == "hears")
    hud.click(MIC0 + 1); talk(hud, 1.2); shot(hud, "other")
    check("a microphone other than the call's gives a warning", hud.devices() == (3, 0, 1) and hud.other())
    ini = (DATA / "settings.ini").read_bytes()
    check("the choice is saved", b"Intel" in ini or "Intel".encode("utf-16-le") in ini)
    hud.click(MIC); u.SetCursorPos(4, 4); talk(hud, 6); shot(hud, "other-footer")
    mics((B, "Zoom"), (C,)); time.sleep(1.2); talk(hud, .5); check("the picked one is unplugged: the call's is used", hud.devices() == (2, 0, 0) and not hud.other())
    mics((A, "", "1"), (B, "Zoom"), (C,)); time.sleep(1.2); check("plugged in again: the picked one is back", hud.devices() == (3, 0, 1))
    hud.click(MIC); hud.click(MIC0); check("automatic again", hud.devices()[1] == 1)
    mics((A, "", "1"), (B, "Zoom", "", "1"), (C,)); time.sleep(1.2); u.SetCursorPos(4, 4); shot(hud, "muted"); check("muted in Windows", hud.says() == "muted")
    hud.click(MIC); u.SetCursorPos(4, 4); time.sleep(5); shot(hud, "muted-footer")
    mics((A, "", "1"), (B, "Zoom"), (C,)); time.sleep(1.2)
    talk(hud, 3, -10, False); shot(hud, "loud"); check("too loud is called distorted", hud.says() == "distorted")
    talk(hud, 5, 75, False); talk(hud, 2, 44); shot(hud, "faint"); check("faint speech is called too quiet", hud.says() == "too quiet")
    talk(hud, 6); shot(hud, "footer"); hud.click(LOCK); u.SetCursorPos(4, 4); talk(hud, 6); shot(hud, "locked"); hotkey("L")
    hud.click(WRITE); time.sleep(.5); talk(hud, 2); shot(hud, "writing"); u.keybd_event(27, 0, 0, 0); u.keybd_event(27, 0, 2, 0); time.sleep(.5)
    mics(); time.sleep(1.2); hud.click(MIC); shot(hud, "none")
    mics(*[(f"Microphone {i} (USB Audio Device)",) for i in range(1, 13)]); time.sleep(1.2)
    n = sum(hud.has(MIC0 + i) for i in range(13)); hud.click(MIC0 + 2)
    for _ in range(20): u.mouse_event(0x800, 0, 0, ctypes.c_ulong(-120 & 0xFFFFFFFF), 0); time.sleep(.03)
    time.sleep(.3); shot(hud, "many"); check(f"12 microphones in a small window: {n} rows fit and the wheel reaches the last", hud.has(MIC0 + 12) and not hud.has(MIC0))
    u.SetWindowPos(hud.h, None, 100, 60, 660, 260, 4); mics((A, "", "1"), (B, "Zoom"), (C,)); time.sleep(1.2); talk(hud, 1); shot(hud, "small")
    hud.click(OFF); check("Turn off stops it", hud.says() == "off"); hotkey("M"); check("Ctrl+Alt+M turns it on", hud.says() != "off"); hud.close()
    hud = Hud(exe, "--listing", settings=None, TELEPROMPTER_MICS=str(FILE), TELEPROMPTER_NOMIC="1"); check("still on after a restart", hud.says() != "off"); hotkey("M"); check("and off again", hud.says() == "off"); hud.close()
    back.kill()
    print("LOOK", fails, "failed")
    sys.exit(fails > 0)


try:
    main(sys.argv[1])
finally:
    subprocess.run(["taskkill", "/f", "/im", Path(sys.argv[1]).name], capture_output=True)
