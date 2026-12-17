"""Map crash RVAs to il2cpp symbols.

1. Parse GameAssembly.dll PE sections (coordinate system check).
2. Scan script.json for "Address"/"Name" entries near target RVAs.
3. Locate known symbols (il2cpp_runtime_class_init, mono_type_size) for sanity.
"""
import json
import re
import struct
import sys

GA = r"C:\Program Files (x86)\Steam\steamapps\common\Phasmophobia\GameAssembly.dll"
SJ = r"C:\Users\slava\Documents\PhasBypass\tooling\output\script.json"

TARGETS = [0x4AE6DC, 0x4AB251]
WINDOWS = 0x4000  # scan window around each target

# --- PE sections ---
with open(GA, "rb") as f:
    pe = f.read()
e_lfanew = struct.unpack_from("<I", pe, 0x3C)[0]
sig = pe[e_lfanew:e_lfanew + 4]
nsec = struct.unpack_from("<H", pe, e_lfanew + 6)[0]
opt_size = struct.unpack_from("<H", pe, e_lfanew + 20)[0]
sec_off = e_lfanew + 24 + opt_size
print(f"PE sig={sig!r} sections={nsec}")
secs = []
for i in range(nsec):
    o = sec_off + i * 40
    name = pe[o:o + 8].rstrip(b"\x00").decode("ascii", "replace")
    vsize, vaddr, rsize, raddr = struct.unpack_from("<IIII", pe, o + 8)
    chars = struct.unpack_from("<I", pe, o + 36)[0]
    secs.append((name, vaddr, vsize, chars))
    print(f"  {name:10s} VA=0x{vaddr:08X} VSize=0x{vsize:08X} Chars=0x{chars:08X}")

# --- scan script.json ---
print("scanning script.json ...")
entries = []  # (addr, name)
pat = re.compile(rb'"Address": (\d+),\s*"Name": "((?:[^"\\]|\\.)*)"')
with open(SJ, "rb") as f:
    data = f.read()
for m in pat.finditer(data):
    entries.append((int(m.group(1)), m.group(2).decode("utf-8", "replace")))
print(f"  {len(entries)} entries")
entries.sort()
addrs = [a for a, _ in entries]

import bisect
for t in TARGETS:
    i = bisect.bisect_left(addrs, t)
    print(f"== target RVA 0x{t:X} ({t})")
    lo = max(0, i - 3)
    hi = min(len(entries), i + 3)
    for j in range(lo, hi):
        a, n = entries[j]
        mark = " <== nearest below" if a <= t else ""
        print(f"  0x{a:X} ({a}) delta={t - a:+d}  {n[:110]}{mark}")

# --- known symbols for coordinate sanity ---
print("== known symbols")
for m in pat.finditer(data[:0]):
    pass
for name_pat in [b"il2cpp_runtime_class_init", b"mono_type_size", b"il2cpp::vm::Runtime"]:
    hits = [(a, n) for a, n in entries if name_pat.decode() in n]
    for a, n in hits[:5]:
        print(f"  0x{a:X} ({a})  {n[:110]}")
    if not hits:
        print(f"  (no entry containing {name_pat.decode()!r})")
