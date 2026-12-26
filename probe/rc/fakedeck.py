"""A stand-in for PowerPoint with a deck of six slides, for pictures of the slide notes. It answers the same names through real COM, from another process."""
import sys
import time
import winreg

sys.coinit_flags = 0      # any thread may be asked
import pythoncom
import win32gui
from PIL import Image, ImageDraw, ImageFont
from win32com.server.util import wrap

CLSID = "{91493441-5A91-11CF-8700-00AA0060263B}"
DECK = [("Welcome", ["Customer service, half a year on"], "Good morning, and thank you for coming.\r- Ten minutes, one request"), ("Why customers wait", ["Two days for a simple answer", "Every question stands in one line"], "The simple questions and the hard ones stand in the same line."),
        ("What we tried", ["Simple questions go to chat", "One region, six weeks"], ""), ("What changed", ["Two days became four hours", "Nobody was hired for it", "Hard cases get twice the time"], ""), ("What it costs", ["One licence", "Two days of training"], ""), ("What we ask", ["Keep it running until spring", "Add one more team"], "")]
COLOURS = [("#23235b", "#ffffff"), ("#fff4e8", "#2b2140"), ("#e9f6f2", "#12362f"), ("#ffffff", "#1d2733"), ("#f4efff", "#2d1f5c"), ("#e2583e", "#ffffff")]


class Obj:
    def __init__(self, **has):
        self._public_attrs_ = [k for k, v in has.items() if not callable(v)]
        self._public_methods_ = [k for k, v in has.items() if callable(v)]
        for k, v in has.items():
            setattr(self, k, v)


def make(**has):
    return wrap(Obj(**has))


def shape(kind, text, size, top):
    words = make(Text=text, Font=make(Size=float(size)))
    return make(Type=14, PlaceholderFormat=make(Type=kind), HasTextFrame=-1, TextFrame=make(HasText=-1 if text else 0, TextRange=words), Top=float(top), Left=40.0)


def many(items):
    return make(Count=len(items), Item=lambda i: items[i - 1])


def draw(i, file, kind, w, h):
    title, lines, _ = DECK[i]
    paper, ink = COLOURS[i]
    im = Image.new("RGB", (w, h), paper)
    d = ImageDraw.Draw(im)
    bold, plain = (ImageFont.truetype(f"C:/Windows/Fonts/{n}.ttf", s) for n, s in (("segoeuib", h // 8), ("segoeui", h // 14)))
    d.rectangle((0, 0, w // 60, h), fill="#ff8a5c")
    d.text((w // 14, h // 8), title, font=bold, fill=ink)
    for k, t in enumerate(lines):
        d.text((w // 14, h * 2 // 5 + k * h // 8), "•  " + t, font=plain, fill=ink)
    im.save(file, "PNG")


def slide(i):
    title, lines, notes = DECK[i]
    head = shape(1, title, 40, 30)
    on = [head, shape(2, "\r".join(lines), 24, 160)]
    return make(SlideIndex=i + 1, SlideID=256 + i, NotesPage=make(Shapes=make(Placeholders=many([shape(1, "", 0, 0), shape(2, notes, 12, 300)]))),
                Shapes=make(HasTitle=-1, Title=head, Count=2, Item=lambda k: on[k - 1]), Export=lambda *a: draw(i, *a))


class View:
    _public_attrs_, _public_methods_ = ["Slide"], ["GotoSlide"]
    at = 1

    @property
    def Slide(self):
        return slides[self.at - 1]

    def GotoSlide(self, n):
        self.at = n


slides = [slide(i) for i in range(len(DECK))]
deck = make(FullName=__file__, Slides=many(slides), PageSetup=make(SlideWidth=960.0, SlideHeight=540.0))
app = make(SlideShowWindows=make(Count=0), ActiveWindow=make(View=wrap(View())), ActivePresentation=deck)
with winreg.CreateKey(winreg.HKEY_CURRENT_USER, r"Software\Classes\PowerPoint.Application\CLSID") as k:
    winreg.SetValueEx(k, None, 0, winreg.REG_SZ, CLSID)
kept = pythoncom.RegisterActiveObject(app, CLSID, 0)
print("ready", flush=True)
k = win32gui.WNDCLASS()      # the app looks for its window before it offers to use the open deck
k.lpszClassName = "PPTFrameClass"
k.lpfnWndProc = {}
win32gui.CreateWindow(win32gui.RegisterClass(k), "", 0, 0, 0, 0, 0, 0, 0, 0, None)
while True:
    win32gui.PumpWaitingMessages()
    time.sleep(.02)
