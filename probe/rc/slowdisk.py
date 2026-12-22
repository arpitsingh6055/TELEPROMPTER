"""A disk that answers late, on demand: whoever opens the file waits until this lets go. Windows calls it an opportunistic lock.
Usage: slowdisk.py teleprompter.exe: how long the window takes to answer after a click that saves a setting."""
import ctypes
import sys
import threading
import time
from ctypes import wintypes as w
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "mic"))
from hud import *

k = ctypes.WinDLL("kernel32", use_last_error=True)
k.CreateFileW.restype = k.CreateEventW.restype = w.HANDLE
k.CreateFileW.argtypes = [w.LPCWSTR, w.DWORD, w.DWORD, ctypes.c_void_p, w.DWORD, w.DWORD, w.HANDLE]
k.DeviceIoControl.argtypes = [w.HANDLE, w.DWORD, ctypes.c_void_p, w.DWORD, ctypes.c_void_p, w.DWORD, ctypes.c_void_p, ctypes.c_void_p]
k.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
k.CloseHandle.argtypes = [w.HANDLE]
OPACITY, MIRROR = 3, 21


class Overlapped(ctypes.Structure):
    _fields_ = [("a", ctypes.c_size_t), ("b", ctypes.c_size_t), ("offset", ctypes.c_uint64), ("event", w.HANDLE)]


class SlowFile:
    """the first one to open the file waits for this many seconds"""
    def __init__(self, path, seconds):
        self.file = k.CreateFileW(str(path), 0x80000000, 7, None, 3, 0x40000000, None)
        assert self.file != w.HANDLE(-1).value, ctypes.get_last_error()
        self.o = Overlapped(event=k.CreateEventW(None, True, False, None))
        ok = k.DeviceIoControl(self.file, 0x90008, None, 0, None, 0, None, ctypes.byref(self.o))  # FSCTL_REQUEST_BATCH_OPLOCK
        assert not ok and ctypes.get_last_error() == 997, f"no lock: {ctypes.get_last_error()}"
        self.used = False
        self.t = threading.Thread(target=self.wait, args=(seconds,))
        self.t.start()

    def wait(self, seconds):
        self.used = k.WaitForSingleObject(self.o.event, 5000) == 0
        if self.used:
            time.sleep(seconds)
        k.CloseHandle(self.file)


def slow_save(hud, seconds=1.5):
    """opens the look panel, then mirrors the text while the settings file answers late. Returns whether the file was really held up,
    and the longest the window took to answer, in ms"""
    if not hud.has(MIRROR):
        hud.click(OPACITY)
    time.sleep(1)
    slow = SlowFile(DATA / "settings.ini", seconds)
    p = hud.send(2, MIRROR) & 0xFFFFFFFF
    u.SetCursorPos(p & 0xFFFF, p >> 16)
    time.sleep(.1)
    u.mouse_event(2, 0, 0, 0, 0)
    u.mouse_event(4, 0, 0, 0, 0)
    worst, end = 0, time.time() + seconds + 1
    while time.time() < end:
        t = time.perf_counter()
        hud.send(1)
        worst = max(worst, (time.perf_counter() - t) * 1000)
        time.sleep(.01)
    slow.t.join()
    return slow.used, worst


if __name__ == "__main__":
    hud = Hud(sys.argv[1])
    used, worst = slow_save(hud)
    hud.close()
    print(f"SLOW DISK: the settings file was held up: {used}. Longest answer from the window: {worst:.0f} ms", flush=True)
