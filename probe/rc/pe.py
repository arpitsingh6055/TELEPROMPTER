"""Reads the protections that a Windows program was really built with. Usage: pe.py x64 a.exe arm64 b.exe"""
import hashlib
import json
import struct
import sys
from pathlib import Path


def look(path, arch):
    d = Path(path).read_bytes()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    machine, count = struct.unpack_from("<HH", d, pe + 4)
    opt = pe + 24
    size = struct.unpack_from("<H", d, pe + 20)[0]
    assert struct.unpack_from("<H", d, opt)[0] == 0x20B, "not a 64-bit program"
    flags = struct.unpack_from("<H", d, opt + 70)[0]
    sections = [struct.unpack_from("<8sIIII", d, opt + size + 40 * i) + struct.unpack_from("<I", d, opt + size + 40 * i + 36) for i in range(count)]

    def at(rva):
        for _, vs, va, rs, raw, _ in sections:
            if va <= rva < va + max(vs, rs):
                return raw + rva - va
        raise ValueError(hex(rva))

    def directory(i):
        return struct.unpack_from("<II", d, opt + 112 + 8 * i)
    names, o = [], at(directory(1)[0])
    while any(d[o:o + 20]):
        n = at(struct.unpack_from("<I", d, o + 12)[0])
        names.append(d[n:d.index(b"\0", n)].decode().lower())
        o += 20
    lc = at(directory(10)[0])
    length = struct.unpack_from("<I", d, lc)[0]
    cookie = struct.unpack_from("<Q", d, lc + 88)[0]
    check, _, table, functions, guard = struct.unpack_from("<QQQQI", d, lc + 112) if length >= 148 else (0, 0, 0, 0, 0)
    manifest = b"<requestedExecutionLevel level=\"asInvoker\"" in d
    net = [n for n in names if n in ("ws2_32.dll", "winhttp.dll", "wininet.dll", "dnsapi.dll", "mswsock.dll", "urlmon.dll", "iphlpapi.dll")]
    tests = {
        "right machine": machine == {"x64": 0x8664, "arm64": 0xAA64}[arch],
        "ASLR": bool(flags & 0x40), "high-entropy ASLR": bool(flags & 0x20), "DEP": bool(flags & 0x100),
        "Control Flow Guard flag": bool(flags & 0x4000), "Control Flow Guard table filled": bool(guard & 0x100 and guard & 0x400 and functions and check),
        "stack cookie": cookie != 0, "no section both writable and executable": not any(c & 0x20000000 and c & 0x80000000 for *_, c in sections),
        "manifest runs as the user": manifest, "no network import": not net,
    }
    return {"file": path, "arch": arch, "sha256": hashlib.sha256(d).hexdigest(), "bytes": len(d), "guarded functions": functions, "imports": names, "checks": tests}


a = sys.argv[1:]
found = [look(a[i + 1], a[i]) for i in range(0, len(a), 2)]
Path("pe-results.json").write_text(json.dumps(found, indent=1))
lines = ["## What the built programs contain", "", "| check | " + " | ".join(f["arch"] for f in found) + " |", "| --- |" + " --- |" * len(found)]
lines += [f"| {k} | " + " | ".join("PASS" if f["checks"][k] else "FAIL" for f in found) + " |" for k in found[0]["checks"]]
lines += [f"| guarded functions | " + " | ".join(str(f["guarded functions"]) for f in found) + " |", "| SHA-256 | " + " | ".join(f["sha256"] for f in found) + " |"]
Path("pe-results.md").write_text("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(0 if all(all(f["checks"].values()) for f in found) else 1)
