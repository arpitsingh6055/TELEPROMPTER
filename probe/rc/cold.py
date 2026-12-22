"""Empties Windows' cache of files in memory every few seconds, so programs have to read fonts and code from the disk again, as after
a restart. For test machines only; needs administrator rights. Usage: cold.py seconds-between"""
import ctypes, sys, time
from ctypes import wintypes as w

nt, adv, k = ctypes.WinDLL("ntdll"), ctypes.WinDLL("advapi32", use_last_error=True), ctypes.WinDLL("kernel32")
k.GetCurrentProcess.restype = w.HANDLE
adv.OpenProcessToken.argtypes = [w.HANDLE, w.DWORD, ctypes.POINTER(w.HANDLE)]


class Privilege(ctypes.Structure):
    _pack_ = 4
    _fields_ = [("count", w.DWORD), ("luid", ctypes.c_int64), ("attributes", w.DWORD)]


adv.LookupPrivilegeValueW.argtypes = [w.LPCWSTR, w.LPCWSTR, ctypes.c_void_p]
adv.AdjustTokenPrivileges.argtypes = [w.HANDLE, w.BOOL, ctypes.c_void_p, w.DWORD, ctypes.c_void_p, ctypes.c_void_p]
token = w.HANDLE()
assert adv.OpenProcessToken(k.GetCurrentProcess(), 0x28, ctypes.byref(token))
p = Privilege(1, 0, 2)
assert adv.LookupPrivilegeValueW(None, "SeProfileSingleProcessPrivilege", ctypes.byref(p, 4))
assert adv.AdjustTokenPrivileges(token, False, ctypes.byref(p), 0, None, None) and not ctypes.get_last_error()
rounds = 0
while True:
    for command in (2, 3, 4):  # empty the working sets, write out changed pages, drop the standby list
        r = nt.NtSetSystemInformation(80, ctypes.byref(ctypes.c_int(command)), 4)
        if not rounds:
            print(f"command {command}: {r & 0xffffffff:#x}", flush=True)
    rounds += 1
    time.sleep(float(sys.argv[1]))
