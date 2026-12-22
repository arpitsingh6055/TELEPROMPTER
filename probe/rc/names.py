"""Turns the addresses that the watchdog wrote into function names, with Microsoft's symbols. Usage: names.py folder-with-dbghelp file..."""
import ctypes
import re
import sys
from ctypes import wintypes as w
from pathlib import Path

ctypes.WinDLL(str(Path(sys.argv[1]) / "symsrv.dll"))
d = ctypes.WinDLL(str(Path(sys.argv[1]) / "dbghelp.dll"))
me = ctypes.c_void_p(0x1234)
d.SymLoadModuleExW.restype = ctypes.c_uint64
d.SymLoadModuleExW.argtypes = [ctypes.c_void_p, w.HANDLE, w.LPCWSTR, w.LPCWSTR, ctypes.c_uint64, w.DWORD, ctypes.c_void_p, w.DWORD]
d.SymFromAddrW.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_void_p]
d.SymGetLineFromAddrW64.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_void_p]
d.SymSetOptions(0x2 | 0x10)  # plain names, with lines
assert d.SymInitializeW(me, None, False)


class Symbol(ctypes.Structure):
    _fields_ = [("size", w.ULONG), ("type", w.ULONG), ("reserved", ctypes.c_uint64 * 2), ("index", w.ULONG), ("bytes", w.ULONG), ("base", ctypes.c_uint64), ("flags", w.ULONG),
        ("value", ctypes.c_uint64), ("address", ctypes.c_uint64), ("register", w.ULONG), ("scope", w.ULONG), ("tag", w.ULONG), ("length", w.ULONG), ("most", w.ULONG), ("name", w.WCHAR * 512)]


class Line(ctypes.Structure):
    _fields_ = [("size", w.DWORD), ("key", ctypes.c_void_p), ("number", w.DWORD), ("file", w.LPWSTR), ("address", ctypes.c_uint64)]


bases = {}
for file in sys.argv[2:]:
    for text in Path(file).read_text(errors="replace").splitlines():
        m = re.match(r"  AT ([0-9a-f]+) (.+)", text)
        if not m or m[2] == "?":
            print(text)
            continue
        rva, path = int(m[1], 16), m[2]
        if path not in bases:
            at = 0x10000000000 + len(bases) * 0x100000000
            bases[path] = d.SymLoadModuleExW(me, None, path, None, at, 0, None, 0) or 0
        s, l, off, col = Symbol(size=88, most=511), Line(size=ctypes.sizeof(Line)), ctypes.c_uint64(), w.DWORD()
        named = bases[path] and d.SymFromAddrW(me, bases[path] + rva, ctypes.byref(off), ctypes.byref(s))
        line = bases[path] and d.SymGetLineFromAddrW64(me, bases[path] + rva, ctypes.byref(col), ctypes.byref(l))
        print(f"  {Path(path).stem}!{s.name if named else '?'} " + (f"line {l.number}" if line else f"+{off.value if named else rva}"))
