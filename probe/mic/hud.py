"""Drives the app's window from a test: the app answers these messages only when TELEPROMPTER_TEST is set."""
import ctypes
import os
import shutil
import subprocess
import time
from ctypes import wintypes
from pathlib import Path

u = ctypes.windll.user32
u.SetProcessDpiAwarenessContext.argtypes = [ctypes.c_void_p]
u.SetProcessDpiAwarenessContext(-4)
u.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
u.SendMessageW.restype = ctypes.c_ssize_t
u.FindWindowW.restype = wintypes.HWND
u.PostMessageW.argtypes = u.SendMessageW.argtypes
RESET, SPEED, PLAY, LOCK, VOICE, WRITE = 1, 4, 5, 8, 23, 35
MIC, OFF, MIC0 = 47, 48, 49
SAYS = ["starting", "blocked", "no microphone", "busy", "muted", "dead", "distorted", "too quiet", "hears", "quiet"]
DATA = Path(os.environ["LOCALAPPDATA"]) / "Teleprompter"


class Hud:
    def __init__(self, exe, *args, settings="", script="Good morning, and thank you for joining. Today I will show you how we cut the time a customer waits for an answer, and what we want to do next.", keep=False, **env):
        DATA.mkdir(exist_ok=True)
        if not keep:      # the scripts of an earlier test would be offered in this one
            shutil.rmtree(DATA / "scripts", ignore_errors=True)
        if settings is not None:
            (DATA / "settings.ini").write_text("[hud]\ndesign=2\ncountdown=0\n" + settings, encoding="utf-8")
        if script is not None:
            (DATA / "script.txt").write_text(script, encoding="utf-8")
        self.p = subprocess.Popen([exe, *args], env=dict(os.environ, TELEPROMPTER_TEST="1", **env))
        self.h = None
        end = time.time() + 15
        while not self.h and time.time() < end:
            time.sleep(.1)
            self.h = u.FindWindowW("TeleprompterHud", None)
        assert self.h, "the app did not open"
        time.sleep(1)

    def send(self, m, w=0):
        return u.SendMessageW(self.h, 0x8000 + m, w, 0)

    def ask(self, n):
        v = self.send(6, n) & 0xFFFFFFFF
        return v - (1 << 32) if v >> 31 else v

    def says(self):
        v = self.ask(19)
        return "off" if v < 0 else SAYS[v & 15]

    def other(self):
        return self.ask(19) > 0 and bool(self.ask(19) >> 4 & 1)

    def devices(self):
        """how many microphones, the one in use, the one a call has open (from 0, -1 for none)"""
        v = self.ask(21)
        return v & 255, (v >> 8 & 255) - 1, (v >> 16 & 255) - 1

    def click(self, button):
        end = time.time() + 3
        while not (p := self.send(2, button) & 0xFFFFFFFF):
            assert time.time() < end, f"button {button} is not on screen"
            time.sleep(.05)
        u.SetCursorPos(p & 0xFFFF, p >> 16)
        time.sleep(.1)
        u.mouse_event(2, 0, 0, 0, 0)
        time.sleep(.03)
        u.mouse_event(4, 0, 0, 0, 0)
        time.sleep(.25)

    def has(self, button):
        return bool(self.send(2, button))

    def close(self):
        u.PostMessageW(self.h, 0x10, 0, 0)
        try:
            self.p.wait(6)
        except subprocess.TimeoutExpired:
            self.p.kill()
        time.sleep(.3)


def hotkey(ch):
    ks = [17, 18, ord(ch)]
    for k in ks:
        u.keybd_event(k, 0, 0, 0)
    for k in reversed(ks):
        u.keybd_event(k, 0, 2, 0)
    time.sleep(.3)
