"""Walks the way of somebody who opens the app for the first time: choose a file, add points, play. It checks each step and takes its picture. Usage: path.py control.exe. The pictures go to the log as text, like those of screens.py."""
import base64
import io
import shutil
import sys
import winreg
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *
from PIL import Image, ImageDraw, ImageFont, ImageGrab
import win32clipboard as clip

exe = str(Path(sys.argv[1]).resolve())
PASTE, SLIDES, SCRIPT, OPENFILE, FILE0, DONE, SLIDE_NEXT, SPREAD, PICS0, UNAIDED = 6, 24, 89, 91, 95, 36, 149, 153, 155, 198
bad = []
WORK = Path(os.environ["TEMP"]) / "path files"
WORK.mkdir(exist_ok=True)
VIEWER = Path(sys.executable).with_name("viewer.exe")      # the app opens nothing with Python itself
shutil.copy(sys.executable, VIEWER)


def check(what, ok):
    print("CHECK", "ok  " if ok else "FAIL", what, flush=True)
    if not ok:
        bad.append(what)


def wait(what, f, seconds=12):
    end = time.time() + seconds
    while not f() and time.time() < end:
        time.sleep(.1)
    check(what, f())


def shot(hud, name, rest=1.4):
    u.SetCursorPos(4, 900)
    time.sleep(rest)
    r = wintypes.RECT()
    u.GetWindowRect(wintypes.HWND(hud.h), ctypes.byref(r))
    b = io.BytesIO()
    ImageGrab.grab((r.left - 12, r.top - 12, r.right + 12, r.bottom + 12)).save(b, "PNG")
    t = base64.b64encode(b.getvalue()).decode()
    for i in range(0, len(t), 8000):
        print(f"PIC after-{name} {i // 8000}/{(len(t) - 1) // 8000} {t[i:i + 8000]}")
    sys.stdout.flush()


def state(hud):
    v = hud.ask(45)
    return dict(pages=v & 0xFFFF, doc=bool(v >> 16 & 1), exact=bool(v >> 17 & 1), waits=bool(v >> 18 & 1))


def write(hud):
    v = hud.ask(8)
    return bool(v & 1 and v & 4)


def copy(t):
    clip.OpenClipboard(); clip.EmptyClipboard(); clip.SetClipboardText(t, clip.CF_UNICODETEXT); clip.CloseClipboard()


def opens(ext):
    """a harmless app for this kind of file: the test machine has no Office"""
    c = winreg.HKEY_CURRENT_USER
    winreg.SetValue(c, rf"Software\Classes\{ext}", winreg.REG_SZ, "PathTest" + ext)
    winreg.SetValue(c, rf"Software\Classes\PathTest{ext}\shell\open\command", winreg.REG_SZ, f'"{VIEWER}" -c "import sys; open(sys.argv[2], \'a\').write(sys.argv[1] + chr(10))" "%1" "{WORK / "opened.log"}"')


def pdf(path):
    pages, big, plain = [], ImageFont.truetype("C:/Windows/Fonts/segoeuib.ttf", 64), ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf", 34)
    for i, (t, paper) in enumerate((("Yearly review", "#23235b"), ("What went well", "#fff4e8"), ("What we learned", "#e9f6f2"), ("The plan for spring", "#f4efff"), ("Thank you", "#e2583e"))):
        im = Image.new("RGB", (1280, 720), paper); d = ImageDraw.Draw(im); ink = "#ffffff" if i in (0, 4) else "#1d2733"
        d.rectangle((0, 0, 20, 720), fill="#ff8a5c"); d.text((90, 100), t, font=big, fill=ink)
        for k in range(3):
            d.text((94, 260 + k * 80), "•  An example line for this page", font=plain, fill=ink)
        pages.append(im)
    pages[0].save(path, save_all=True, append_images=pages[1:])


def go(size="1040 640", paper=4, script="", pick=None, **more):
    env = dict(TELEPROMPTER_LANDING="1", TELEPROMPTER_NOMIC="1", TELEPROMPTER_NOSIGNS="1", **more)
    if pick:
        env["TELEPROMPTER_PICK"] = str(pick)
    return Hud(exe, "--listing", settings=f"rect=60 40 {size}\npaper={paper}\n", script=script, **env)


u.SystemParametersInfoW(0x1043, 0, ctypes.c_void_p(1), 0)


class Mode(ctypes.Structure):
    _fields_ = [("name", ctypes.c_wchar * 32), ("ver", ctypes.c_ushort * 2), ("size", ctypes.c_ushort), ("extra", ctypes.c_ushort), ("fields", wintypes.DWORD), ("union", ctypes.c_byte * 16), ("shorts", ctypes.c_short * 5),
                ("form", ctypes.c_wchar * 32), ("log", ctypes.c_ushort), ("bits", wintypes.DWORD), ("w", wintypes.DWORD), ("h", wintypes.DWORD), ("rest", wintypes.DWORD * 10)]


m = Mode()
m.size, m.w, m.h, m.fields = ctypes.sizeof(Mode), 1920, 1080, 0x80000 | 0x100000
u.ChangeDisplaySettingsW(ctypes.byref(m), 0)
page = subprocess.Popen([sys.executable, "-c", "import tkinter\nr = tkinter.Tk(); r.overrideredirect(True); r.geometry('1920x1080+0+0'); r.configure(bg='#dfe6f2'); r.mainloop()"])
time.sleep(1.5)
review, letter, deck, text = WORK / "Yearly review.pdf", WORK / "Project report.docx", WORK / "Spring plan.pptx", WORK / "My talk.txt"
pdf(review)
for f in (letter, deck):
    f.write_bytes(b"example")
text.write_text("Good morning, and thank you for coming.")
for e in (".docx", ".pptx"):      # a PDF opens in the browser of the machine
    opens(e)
docs = Path(os.environ["USERPROFILE"]) / "Documents"
docs.mkdir(exist_ok=True)
for n in ("Quarterly report.docx", "Board minutes.pdf", "Team day.pptx"):
    (docs / n).write_text("example")

# 1. The first start, and a PDF
hud = go(pick=review); c = hud.click
check("the first start offers one big button, and two ways without a file", all(hud.has(i) for i in (OPENFILE, PASTE, WRITE)))
shot(hud, "1-start", 2.5)
c(OPENFILE); wait("a PDF: there is a place to write for each of its 5 pages", lambda: write(hud) and state(hud) == dict(pages=5, doc=True, exact=True, waits=False))
wait("its pages can be seen", lambda: hud.ask(43) == 5); shot(hud, "2-pdf-first-page")
copy("Thank you for coming. This page shows how the year went.\n- Two teams\n- One goal"); c(PASTE); time.sleep(.5); check("a short text goes on this page", hud.ask(41) == 1 and hud.ask(42) & 255 == 0)
c(SLIDE_NEXT); check("the next page is open", hud.ask(40) == 2); shot(hud, "3-pdf-second-page")
copy("\n\n".join(f"Page {i + 1}\nThis is what I say about page {i + 1}, in one or two sentences." for i in range(5))); c(PASTE); wait("a whole talk is offered to all pages", lambda: hud.ask(42) & 255 == 5); shot(hud, "4-whole-talk")
c(SPREAD); wait("all pages are ready", lambda: hud.ask(41) == 5); shot(hud, "5-all-ready"); c(DONE); time.sleep(.6); check("the script has 5 parts", hud.ask(3) == 5); shot(hud, "6-ready-to-play", .8)
c(SCRIPT); time.sleep(.8); shot(hud, "7-file-panel"); check("the file is listed to go on with", hud.has(FILE0)); hud.close()

# 2. It is kept
hud = go(pick=review, script="My own words, from before."); c = hud.click
check("a later start begins with the file as well", hud.has(OPENFILE) and hud.has(FILE0)); shot(hud, "0-later-start"); c(OPENFILE); wait("the points are back, ready to read", lambda: hud.ask(3) == 5 and not hud.ask(8) & 1); shot(hud, "8-back-again"); c(SCRIPT); c(SLIDES); time.sleep(.4); check("one press goes back to the own script", hud.send(4) == 5); hud.close()

# 3. A document with an unknown number of pages, dark
hud = go(pick=letter, paper=0); c = hud.click
c(OPENFILE); wait("a Word file: it starts with one page", lambda: write(hud) and state(hud)["pages"] == 1 and not state(hud)["exact"]); shot(hud, "9-word-first-page")
copy("The first page is the summary."); c(PASTE); time.sleep(.5); c(SLIDE_NEXT); time.sleep(.3); check("another page can be added", state(hud)["pages"] == 2 and hud.ask(40) == 2); shot(hud, "10-word-next-page"); c(DONE); time.sleep(.4); check("an empty last page is not kept", state(hud)["pages"] == 1); hud.close()

# 4. A deck without PowerPoint, plain text, a program
hud = go(pick=deck); hud.click(OPENFILE); wait("without PowerPoint a deck is written for all the same", lambda: write(hud) and state(hud)["doc"]); hud.close()
hud = go(pick=text); hud.click(OPENFILE); wait("plain text is the script itself", lambda: hud.send(4) == 7 and not state(hud)["doc"]); hud.close()
hud = go(pick=exe); hud.click(OPENFILE); time.sleep(1); check("a program is refused", not write(hud) and hud.has(OPENFILE)); hud.close()

# 5. PowerPoint is there, with another deck in front
fake = subprocess.Popen([sys.executable, str(Path(__file__).with_name("fakedeck.py"))], stdout=subprocess.PIPE, text=True)
print("DECK", fake.stdout.readline().strip())
hud = go(pick=deck); c = hud.click
c(OPENFILE); wait("it waits for the chosen deck, not for the one in front", lambda: state(hud)["waits"]); shot(hud, "11-waiting", .6); time.sleep(6); check("still waiting", state(hud)["waits"] and not write(hud)); shot(hud, "12-waiting-longer", .3)
c(UNAIDED); wait("and one can go on without it", lambda: write(hud) and state(hud)["doc"]); hud.close()
hud = go("800 480", script="My own words, from before."); c = hud.click
shot(hud, "13-middle-size"); c(SLIDES); wait("the open deck can be used as before", lambda: hud.ask(3) == 6 or state(hud)["pages"] == 6); hud.close()
hud = go("700 308"); shot(hud, "14-low"); hud.close()
fake.kill(); page.kill()
log = (WORK / "opened.log").read_text() if (WORK / "opened.log").exists() else ""
print("opened:", log.replace(str(WORK), ""))
check("the Word file and the deck were handed to their app", "Project report.docx" in log and "Spring plan.pptx" in log)
print("PATH", "all steps passed" if not bad else f"{len(bad)} FAILED: {bad}")
sys.exit(1 if bad else 0)
