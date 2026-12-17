"""Cross-run comparison:
1. GameAssembly RVA sequences from 19:00 (vanilla) vs 19:15 (fixed proxy) logs.
2. Tail signatures of 18:25/18:32/18:40/18:44/18:55 logs (SIGABRT? CloudCode? early crash?).
3. Which runs loaded our proxy winhttp.dll (module size in each dump vs deployed DLL sizes).
"""
import os
import re
import struct

CRASHES = r"C:\Users\slava\AppData\Local\Temp\Kinetic Games\Phasmophobia\Crashes"
RUNS = {
    "18:25": "Crash_2026-12-17_152508228",
    "18:32": "Crash_2026-12-17_153254265",
    "18:40": "Crash_2026-12-17_154018913",
    "18:44": "Crash_2026-12-17_154453847",
    "18:55": "Crash_2026-12-17_155544386",
    "19:00": "Crash_2026-12-17_160051198",
    "19:03": "Crash_2026-12-17_160319681",
    "19:15": "Crash_2026-12-17_161502879",
}

frame_re = re.compile(r"^(0x[0-9a-fA-F]{8,16})\s+\(([^)]+)\)\s*(.*)$")

def ga_rvas(logpath):
    """GameAssembly frame RVAs are absolute addrs; need base. Extract raw addrs instead:
    return list of (addr) for GameAssembly frames."""
    out = []
    with open(logpath, encoding="utf-8", errors="replace") as f:
        for ln in f:
            m = frame_re.match(ln.strip())
            if m and m.group(2).lower().startswith("gameassembly"):
                out.append(int(m.group(1), 16))
    return out

def log_signature(logpath):
    with open(logpath, encoding="utf-8", errors="replace") as f:
        lines = f.read().splitlines()
    sig = {"lines": len(lines)}
    for key, pats in [
        ("SIGABRT", ["received signal from system: SIGABRT"]),
        ("SIGSEGV", ["received signal from system: SIGSEGV"]),
        ("stack_frames", ["stack frames"]),
        ("cloudcode", ["CloudCode"]),
        ("selfreport", ["SelfReport", "SelfPlayerReport"]),
        ("mono_type_size", ["mono_type_size"]),
        ("vivox", ["Vivox", "vivox"]),
        ("exception", ["Exception:", "Exception :"]),
        ("abort", ["abort"]),
    ]:
        sig[key] = sum(1 for ln in lines if any(p in ln for p in pats))
    # last non-empty line
    ne = [ln for ln in lines if ln.strip()]
    sig["last"] = ne[-1][:120] if ne else ""
    # first Exception line
    for ln in lines:
        if "Exception" in ln:
            sig["first_exc"] = ln.strip()[:140]
            break
    return sig

print("== LOG SIGNATURES ==")
for label, d in RUNS.items():
    p = os.path.join(CRASHES, d, "Player.log")
    if os.path.exists(p):
        sig = log_signature(p)
        print(f"{label}: {sig}")
    else:
        print(f"{label}: (no Player.log)")

print("\n== GAMEASSEMBLY FRAME ADDR SEQUENCES ==")
seqs = {}
for label, d in RUNS.items():
    p = os.path.join(CRASHES, d, "Player.log")
    if os.path.exists(p):
        a = ga_rvas(p)
        seqs[label] = a
        print(f"{label}: {len(a)} GameAssembly frames, first=0x{a[0]:X} last=0x{a[-1]:X}" if a else f"{label}: none")

# compare 19:00 vs 19:15 by low-12-bit offset patterns (ASLR-independent-ish: compare deltas)
def delta_sig(addrs):
    ds = []
    for i in range(1, min(len(addrs), 40)):
        ds.append(addrs[i] - addrs[i - 1])
    return ds

if "19:00" in seqs and "19:15" in seqs:
    d0, d1 = delta_sig(seqs["19:00"]), delta_sig(seqs["19:15"])
    print("\n19:00 vs 19:15 deltas equal (first 40):", d0 == d1)
    if d0 != d1:
        for i, (a, b) in enumerate(zip(d0, d1)):
            if a != b:
                print(f"  first diff at idx {i}: 19:00={a} 19:15={b}")
                break

print("\n== MODULE CHECK: our proxy loaded? ==")
GA_BASE_HINT = {}
def read_modules(path):
    with open(path, "rb") as f:
        d = f.read()
    nstreams = struct.unpack_from("<I", d, 8)[0]
    dir_rva = struct.unpack_from("<I", d, 12)[0]
    mods = []
    for i in range(nstreams):
        off = dir_rva + i * 12
        stype, dsize, rva = struct.unpack_from("<III", d, off)
        if stype == 4:
            n = struct.unpack_from("<I", d, rva)[0]
            for j in range(n):
                o = rva + 4 + j * 108
                base = struct.unpack_from("<Q", d, o)[0]
                size = struct.unpack_from("<I", d, o + 8)[0]
                name_rva = struct.unpack_from("<I", d, o + 20)[0]
                slen = struct.unpack_from("<I", d, name_rva)[0]
                name = d[name_rva + 4:name_rva + 4 + slen].decode("utf-16-le", "replace")
                mods.append((name, base, size))
    return mods

for label, d in RUNS.items():
    p = os.path.join(CRASHES, d, "crash.dmp")
    if not os.path.exists(p):
        continue
    mods = read_modules(p)
    wh = [(n, b, s) for n, b, s in mods if "winhttp" in n.lower()]
    viv = [(n, b, s) for n, b, s in mods if "vivox" in n.lower()]
    print(f"{label}: {len(mods)} modules; winhttp={[(hex(b), hex(s)) for _, b, s in wh]}; vivox={[(os.path.basename(n), hex(s)) for n, _, s in viv]}")

print("\n== DEPLOYED DLL SIZES ==")
for p in [r"C:\Program Files (x86)\Steam\steamapps\common\Phasmophobia\winhttp.dll",
          r"C:\Windows\System32\winhttp.dll",
          r"C:\Users\slava\Documents\PhasBypass\x64\Release\PhasBypass.dll"]:
    if os.path.exists(p):
        print(f"  {p}: {os.path.getsize(p)} (0x{os.path.getsize(p):X})")
