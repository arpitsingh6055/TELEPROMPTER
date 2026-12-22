"""Watches from another process, to tell a pause of the app from a pause of the whole machine. It prints when it was held up itself, and
when no thread of teleprompter.exe has run for a while although one of them should have. Usage: outside.py"""
import ctypes
import struct
import time

ask = ctypes.WinDLL("ntdll").NtQuerySystemInformation
buf, n = ctypes.create_string_buffer(8 << 20), ctypes.c_ulong()
before, seen, quiet = time.perf_counter(), None, 0
print(f"OUTSIDE starts {time.strftime('%H:%M:%S')}", flush=True)
while True:
    time.sleep(.03)
    now = time.perf_counter()
    if now - before > .25:
        print(f"OUTSIDE {time.strftime('%H:%M:%S')} this process was held up for {(now - before) * 1000:.0f} ms", flush=True)
    before = now
    if ask(5, buf, len(buf), ctypes.byref(n)) < 0:
        continue
    raw, at, threads = buf.raw[:n.value], 0, []
    while True:
        step, count = struct.unpack_from("<II", raw, at)
        size, _, name = struct.unpack_from("<HHxxxxQ", raw, at + 0x38)
        if size == 32:  # teleprompter.exe in UTF-16
            i = name - ctypes.addressof(buf)
            if raw[i:i + size].decode("utf-16-le").lower() == "teleprompter.exe":
                for t in range(count):
                    b = at + 0x100 + t * 0x50
                    threads.append((struct.unpack_from("<Q", raw, b + 0x30)[0], *struct.unpack_from("<III", raw, b + 0x40)))
        if not step:
            break
        at += step
    # (id, switches, state, reason): the watchdog and the heartbeat inside the app run every 10 ms, so the app as a whole never rests
    key = tuple(t[:2] for t in threads)
    if key != seen or not threads:
        if quiet and now - quiet > .25:
            print(f"OUTSIDE {time.strftime('%H:%M:%S')} no thread of the app ran for {(now - quiet) * 1000:.0f} ms. State and wait reason of each: {states}", flush=True)
        seen, quiet = key, now
    states = [t[2:] for t in threads]
