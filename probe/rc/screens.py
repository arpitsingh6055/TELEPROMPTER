"""Pictures of the window in each situation, for a before and after, and short films of how it moves. Usage: screens.py control.exe after. They go to the log as text, because that is the only way out of some test machines."""
import base64
import io
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *
from PIL import ImageGrab

exe, side = str(Path(sys.argv[1]).resolve()), sys.argv[2]
TALK = "# Opening\nGood morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer. [look at the camera]\n# What we tried\nWe moved the most common questions to chat, and gave the phone team more time for the hard ones.\n# What we ask\nWe would like to keep the pilot running until spring, and add one more team."
FONT, OPACITY, SNAP, SETTINGS, SCRIPT, OPENFILE, FRESH, THEME = 2, 3, 7, 90, 89, 91, 40, 31
NEXT, FROST, HOTKEYS, THUMB = 129, 131, 84, 132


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
    frames[0].save(b, "WEBP", save_all=True, append_images=frames[1:], duration=[max(1, round((q - p) * 1000)) for p, q in zip(at, last)], quality=78, method=2, loop=0)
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
c.create_oval(900, -60, 1500, 420, width=0, fill='#f2784b')
c.create_oval(260, 330, 640, 730, width=0, fill='#5a4fcf')
c.create_oval(1080, 460, 1560, 900, width=0, fill='#2fb7a8')
c.create_text(470, 120, anchor='w', text='Answers in minutes, not hours', font=('Segoe UI', 34, 'bold'), fill='#1d2733')
for i, t in enumerate(('Chat takes the simple questions', 'The phone team has time for hard cases', 'One more team from spring')):
    c.create_text(500, 230 + i * 64, anchor='w', text=t, font=('Segoe UI', 24), fill='#1d2733')
r.mainloop()
"""
    p = subprocess.Popen([sys.executable, "-c", code])
    time.sleep(2)
    return p


def go(script, settings, keep=False):
    return Hud(exe, "--listing", settings=settings, script=script, keep=keep, TELEPROMPTER_NOMIC="1")


def paced(*steps):
    def run():
        for f, wait in steps:
            f()
            time.sleep(wait)
    return run


u.SystemParametersInfoW(0x1043, 0, ctypes.c_void_p(1), 0)      # these machines have animations switched off


class Mode(ctypes.Structure):
    _fields_ = [("name", ctypes.c_wchar * 32), ("ver", ctypes.c_ushort * 2), ("size", ctypes.c_ushort), ("extra", ctypes.c_ushort), ("fields", wintypes.DWORD), ("union", ctypes.c_byte * 16), ("shorts", ctypes.c_short * 5),
                ("form", ctypes.c_wchar * 32), ("log", ctypes.c_ushort), ("bits", wintypes.DWORD), ("w", wintypes.DWORD), ("h", wintypes.DWORD), ("rest", wintypes.DWORD * 10)]


m = Mode()      # a screen of a usual size; the test machines start with a small one
m.size, m.w, m.h, m.fields = ctypes.sizeof(Mode), 1920, 1080, 0x80000 | 0x100000
print("resolution", u.ChangeDisplaySettingsW(ctypes.byref(m), 0), u.GetSystemMetrics(0), u.GetSystemMetrics(1))
DATA.mkdir(exist_ok=True)
(DATA / "settings.ini").unlink(missing_ok=True)
back = backdrop()
hud = go("", None)
shot(hud, "1-first-start")
v = hud.ask(24)
print(f"GLASS {v & 0xFFFFFFFF:#010x}, blurred {hud.ask(26)}")
hud.close()
PLACE = "rect=420 60 1040 640\n"
LIGHT = PLACE + "paper=4\n"
hud = go(TALK, LIGHT)
c = hud.click
shot(hud, "2-reading")
film(hud, "sections", paced((lambda: time.sleep(.3), 0), (lambda: c(NEXT), 1.9), (lambda: c(NEXT), 1.9), (lambda: c(THUMB), 1.7)), 6.4)
c(NEXT); shot(hud, "2b-second"); c(NEXT); shot(hud, "2c-third"); c(RESET)
shot(hud, "3-hover-camera", SNAP)
for b, n in ((OPACITY, "4-look"), (SPEED, "5-speed"), (FONT, "8b-text"), (SETTINGS, "8-settings")):
    c(b); shot(hud, n, rest=1); c(b)
c(SCRIPT); shot(hud, "6-script")
docs = Path(os.environ["USERPROFILE"]) / "Documents"
docs.mkdir(exist_ok=True)
for n in ("Quarterly report.docx", "Board minutes.pdf", "Speech for Friday.txt"):
    (docs / n).write_text("example")
c(SCRIPT)
c(PLAY); shot(hud, "8d-playing", rest=3.4); c(PLAY)
for i, n in ((THEME, "graphite"), (THEME + 1, "black"), (THEME + 2, "ocean"), (THEME + 3, "sakura")):
    c(OPACITY); c(i); c(OPACITY); shot(hud, "theme-" + n, rest=1.8)
c(OPACITY); c(FROST); c(OPACITY)
film(hud, "panels", paced((lambda: time.sleep(.2), 0), (lambda: c(SCRIPT), .8), (lambda: c(FONT), .6), (lambda: c(OPACITY), .6), (lambda: c(SETTINGS), .8), (lambda: c(HOTKEYS), .5), (lambda: c(HOTKEYS), .4), (lambda: c(SETTINGS), .5)), 6.4)
film(hud, "play", paced((lambda: c(PLAY), .1), (lambda: u.SetCursorPos(4, 900), 2.6), (lambda: c(PLAY), .5), (lambda: c(RESET), 1.0)), 5.2)
c(WRITE); shot(hud, "a-write"); c(FRESH); shot(hud, "b-outlines"); hud.close()
hud = go(TALK, PLACE.replace("1040 640", "800 360") + "paper=4\n")
shot(hud, "c-low"); hud.click(SCRIPT); shot(hud, "c-low-script", rest=1); hud.close()

# The scripts that are kept, the report after a run, and the shortcuts
LIBRARY, KEYS, SCRIPT0, DROP0 = 200, 201, 206, 238
OTHERS = {"Welcome speech for Friday": 210, "Quarterly review, spoken version": 640, "Product demo, five minutes": 720, "Toast for Meera and Jonas": 160, "Podcast introduction": 95, "Lecture 4: why bridges hum": 1900, "Answers to hard questions": 380}
(DATA / "scripts").mkdir(exist_ok=True)
for i, (t, n) in enumerate(OTHERS.items()):
    p = DATA / "scripts" / f"example-{i}.txt"
    p.write_text(f"# {t}\n" + "word " * n, encoding="utf-8")
    os.utime(p, (time.time() - (i * 2.6 + .1) * 86400,) * 2)
POINTS = "# Why we are here\n- One request, ten minutes\n- The wait of our customers\n# What we tried\n- Simple questions went to chat\n- The phone team took the hard ones\n# What changed\n- Two days became four hours\n- Nobody was hired for it\n# What we ask\n- Keep it until spring\n- One more team"


def run(waits):
    """speaks from the points: each wait is the time for one. The report comes with a press after the last one, or with a pause there"""
    for t in waits:
        time.sleep(t)
        if hud.ask(49) != 202: c(NEXT)
    if hud.ask(49) != 202: time.sleep(1); c(PLAY)
    wait(lambda: hud.ask(49) == 202, 3, "the report")


def wait(f, seconds, what):
    end = time.time() + seconds
    while not f() and time.time() < end:
        time.sleep(.1)
    print("WAIT", what, "ok" if f() else "NEVER")


hud = go(TALK, LIGHT, keep=True); c = hud.click
c(OPACITY); c(FROST); c(OPACITY); c(SCRIPT); time.sleep(.6); shot(hud, "s1-file", rest=1); c(LIBRARY); time.sleep(.6); shot(hud, "s2-library", rest=1); c(DROP0 + 2); shot(hud, "s3-delete", rest=1); c(SCRIPT)
c(SETTINGS); shot(hud, "s4-settings", rest=1); c(KEYS); shot(hud, "s5-keys", rest=1); hud.close()
hud = go(POINTS, LIGHT + "countdown=0\nlength=1\n", keep=True); c = hud.click
c(PLAY); run((.5, 1.5, 1, 1, 3.4, .6, 1, .4, .3, 1.2, .8, .8)); shot(hud, "s6-first-run", rest=1); c(205); run((.4, 1, 1, .7, 1.6, 1, 1, 1, .3, 2.2, 1, .8)); shot(hud, "s7-second-run", rest=1)
c(OPACITY); c(THEME); c(OPACITY); c(SPEED); shot(hud, "s8-speed", rest=1); c(202); shot(hud, "s9-run-dark", rest=1); hud.close()
hud = go(TALK, PLACE.replace("1040 640", "700 308") + "paper=2\n", keep=True); c = hud.click
c(SCRIPT); time.sleep(.6); shot(hud, "s10-low-file", rest=1); c(LIBRARY); time.sleep(.6); shot(hud, "s11-low-library", rest=1); c(SCRIPT); c(SETTINGS); shot(hud, "s12-low-settings", rest=1); c(KEYS); shot(hud, "s13-low-keys", rest=1); hud.close()

# Notes for the slides of a deck, with a stand-in for PowerPoint: these machines have none.
PICS0, SLIDE_WORDS, SPREAD, SLIDES = 155, 150, 153, 24
DOCS = ("Annual review.pptx", "Spring plan.pptx", "Team day.pptx")
for n in DOCS:
    (docs / n).write_text("example")
hud = go(TALK, LIGHT); c = hud.click
hotkey("N"); time.sleep(1); shot(hud, "n0-no-deck-open"); hud.close()
fake = subprocess.Popen([sys.executable, str(Path(__file__).with_name("fakedeck.py"))], stdout=subprocess.PIPE, text=True)
print("DECK", fake.stdout.readline().strip())


def clip(t):
    import win32clipboard as w
    w.OpenClipboard(); w.EmptyClipboard(); w.SetClipboardText(t, w.CF_UNICODETEXT); w.CloseClipboard()


SPEECH = "\n\n".join(f"**Slide {i + 1}: {t}**\n{x}" for i, (t, x) in enumerate((
    ("Welcome", "Good morning, and thank you for coming. I have ten minutes and one request."), ("Why customers wait", "Most of the wait has one cause. The simple questions and the hard ones stand in the same line."), ("What we tried", "We moved the simple questions to chat, for one region, for six weeks."),
    ("What changed", "The wait went from two days to four hours. Nobody was hired for it."), ("What it costs", "One licence, and two days of training for each team."), ("What we ask", "Please let us keep it running until spring, with one more team."))))
clip(SPEECH)
hud = go(TALK, PLACE.replace("1040 640", "800 360") + "paper=4\n"); c = hud.click
c(SCRIPT); c(SLIDES); wait(lambda: hud.ask(3) == 6, 8, "six slides"); time.sleep(1); c(WRITE); c(PICS0 + 3); shot(hud, "n8-low", rest=1.4); c(6); wait(lambda: hud.ask(42) & 255 == 6, 5, "an offer in a low window"); shot(hud, "n9-low-paste", rest=1); hud.close()
hud = go(TALK, PLACE.replace("1040 640", "720 600") + "paper=1\n"); c = hud.click
c(SCRIPT); c(SLIDES); wait(lambda: hud.ask(3) == 6, 8, "six slides"); time.sleep(1); c(WRITE); c(PICS0 + 1); wait(lambda: hud.ask(43) == 6, 15, "six pictures"); shot(hud, "n10-narrow", rest=1.4); hud.close()
hud = go(TALK, LIGHT); c = hud.click
c(SCRIPT); c(SLIDES); wait(lambda: hud.ask(3) == 6, 8, "six slides"); time.sleep(1.5); c(SCRIPT); shot(hud, "n1-choices", rest=1); c(WRITE)
wait(lambda: hud.ask(43) == 6, 15, "six pictures"); shot(hud, "n2-first-slide", rest=1.4)
c(PICS0 + 3); shot(hud, "n3-empty-slide", rest=1.4); c(SLIDE_WORDS); shot(hud, "n4-words-of-the-slide", rest=1)
c(6); wait(lambda: hud.ask(42) & 255 == 6, 5, "an offer for six slides"); shot(hud, "n5-paste-a-talk", rest=1.2)
film(hud, "slides", paced((lambda: time.sleep(.4), 0), (lambda: c(SPREAD), 1.2), (lambda: c(149), 1.2), (lambda: c(149), 1.2), (lambda: c(PICS0 + 5), 1.2)), 6)
shot(hud, "n6-all-ready", rest=1); c(36); shot(hud, "n7-reading-slides", rest=1.4); hud.close()
fake.kill(); back.kill()


def plain(colour, text):
    """a page of one colour with lines of small text, the hardest thing to read over"""
    code = f"""
import tkinter
r = tkinter.Tk(); r.overrideredirect(True); w, h = r.winfo_screenwidth(), r.winfo_screenheight(); r.geometry('%dx%d+0+0' % (w, h))
c = tkinter.Canvas(r, width=w, height=h, highlightthickness=0, bg='{colour}'); c.pack()
for i in range(40): c.create_text(430, 40 + i * 27, anchor='w', text='The quarterly figures for each region are shown below, with last year for comparison. ' * 2, font=('Segoe UI', 13), fill='{text}')
r.mainloop()
"""
    p = subprocess.Popen([sys.executable, "-c", code]); time.sleep(2); return p


def readable(hud, name):
    """how much the letters stand out from what is right beside them: the contrast of the brightest tenth against the darkest within four pixels"""
    x0, y0, x1, y1 = area(hud); im = ImageGrab.grab((x0 + 360, y0 + 150, x1 - 40, y0 + 480)).convert("RGB"); w, h = im.size; px = im.load()
    lin = [v / 255 / 12.92 if v <= 10 else ((v / 255 + .055) / 1.055) ** 2.4 for v in range(256)]; lum = [[.2126 * lin[px[x, y][0]] + .7152 * lin[px[x, y][1]] + .0722 * lin[px[x, y][2]] for x in range(w)] for y in range(h)]
    r = sorted((lum[y][x] + .05) / (min(lum[y][max(0, x - 4)], lum[y][min(w - 1, x + 4)], lum[max(0, y - 4)][x], lum[min(h - 1, y + 4)][x]) + .05) for y in range(0, h, 2) for x in range(0, w, 2) if lum[y][x] > .80)
    print(f"READABLE over {name}: {len(r)} points, the weakest tenth {r[len(r) // 10]:.1f}, the middle {r[len(r) // 2]:.1f}" if r else f"READABLE over {name}: no white letters")


def spoken(path):
    """the talk read aloud by the voice of the test machine, with a remark that is not in it"""
    say = "Good morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer. By the way, can everybody hear me well at the back of the room? We moved the most common questions to chat, and gave the phone team more time for the hard ones."
    subprocess.run(["powershell", "-NoProfile", "-Command", f"Add-Type -AssemblyName System.Speech; $s = New-Object System.Speech.Synthesis.SpeechSynthesizer; $f = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(16000, 16, 1); $s.SetOutputToWaveFile('{path}', $f); $s.Speak('{say}'); $s.Dispose()"], check=True)


CLEAR = PLACE + "paper=4\ncountdown=0\nglass=%d\n"
for colour, ink, n in (("#ffffff", "#333333", "white"), ("#101418", "#c8d0d8", "black")):
    page = plain(colour, ink); hud = go(TALK, CLEAR % 35); hud.click(PLAY); shot(hud, "glass-over-" + n, rest=1.6); readable(hud, n)
    if n == "white":
        point(hud, NEXT); time.sleep(1); b = io.BytesIO(); ImageGrab.grab(area(hud)).save(b, "PNG"); out("glass-controls", b.getvalue())
    hud.close(); page.kill()
page = plain("#ffffff", "#333333"); hud = go(TALK, CLEAR % 10); hud.click(PLAY); shot(hud, "glass-clearest", rest=1.6); readable(hud, "white, clearest"); hud.close(); page.kill()
back = backdrop(); wav = str(Path(os.environ["TEMP"]) / "talk.wav"); spoken(wav)
hud = Hud(exe, "--listing", settings=CLEAR % 35, script=TALK, TELEPROMPTER_WAV=wav); u.SetCursorPos(4, 900)
hud.click(PLAY); u.PostMessageW(wintypes.HWND(hud.h), 0x312, 12, 0); t0 = time.time()
while not hud.ask(16) & 2 and time.time() - t0 < 30: time.sleep(.1)
print(f"RECOGNIZER ready after {time.time() - t0:.1f} s"); u.SendMessageW(wintypes.HWND(hud.h), 0x8000 + 15, 0, 0)
film(hud, "voice", paced((lambda: time.sleep(7), 0), (lambda: shot(hud, "voice-following", rest=0), 0), (lambda: time.sleep(6), 0), (lambda: shot(hud, "voice-off-script", rest=0), 0), (lambda: time.sleep(5), 0), (lambda: shot(hud, "voice-back", rest=0), 0)), 20)
print("PLACE", hud.ask(14), "matches", hud.ask(15)); hud.close(); back.kill()
