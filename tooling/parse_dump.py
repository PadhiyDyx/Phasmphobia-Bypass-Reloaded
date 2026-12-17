"""Parse Windows minidump exception streams + module list.

Usage: python parse_dump.py <dump.dmp> [more.dmp ...]

Extracts per dump:
  - exception stream: code, flags, address, parameters, faulting thread id
  - module list: base/size/name
  - maps exception address -> module + RVA
  - dumps the faulting thread's context registers (x64) if present
"""
import struct
import sys

MT_EXCEPTION = 6
MT_MODULE_LIST = 4
MT_THREAD_LIST = 3
MT_SYSTEM_INFO = 7

# x64 CONTEXT register order (Windows)
X64_REG_NAMES = [
    "P1Home","P2Home","P3Home","P4Home","P5Home","P6Home",
    "ContextFlags","MxCsr",
    "SegCs","SegDs","SegEs","SegFs","SegGs","SegSs",
    "EFlags",
    "Rip","Dr0","Dr1","Dr2","Dr3","Dr6","Dr7",
    "Rax","Rcx","Rdx","Rbx","Rsp","Rbp","Rsi","Rdi",
    "R8","R9","R10","R11","R12","R13","R14","R15",
]


def read_u32(buf, off):
    return struct.unpack_from("<I", buf, off)[0]


def read_u64(buf, off):
    return struct.unpack_from("<Q", buf, off)[0]


def cstr(buf, rva, maxlen=260):
    # MINIDUMP_STRING = ULONG Length (bytes) + UTF-16LE data
    if rva + 4 <= len(buf):
        length = struct.unpack_from("<I", buf, rva)[0]
        if 0 < length <= maxlen * 2 and length % 2 == 0 and rva + 4 + length <= len(buf):
            try:
                s = buf[rva + 4: rva + 4 + length].decode("utf-16-le", "replace")
                if s:
                    return s
            except Exception:
                pass
    end = buf.find(b"\x00", rva, rva + maxlen)
    if end == -1:
        end = rva + maxlen
    return buf[rva:end].decode("utf-8", "replace")


def parse(path):
    with open(path, "rb") as f:
        buf = f.read()

    sig = buf[0:4]
    if sig != b"MDMP":
        print(f"  !! not a minidump: {sig!r}")
        return
    nstreams = read_u32(buf, 8)
    dir_rva = read_u32(buf, 12)

    streams = {}
    for i in range(nstreams):
        off = dir_rva + i * 12
        stype, dsize, srva = struct.unpack_from("<III", buf, off)
        streams[stype] = (srva, dsize)

    out = {"modules": []}

    # system info: gives processor arch + number of processors
    if MT_SYSTEM_INFO in streams:
        srva, _ = streams[MT_SYSTEM_INFO]
        arch = read_u32(buf, srva)  # MINIDUMP_SYSTEM_INFO::ProcessorArchitecture
        out["arch"] = arch  # 9 = PROCESSOR_ARCHITECTURE_AMD64, 0 = x86, 12 = arm64? (12=ARM, 5=ARMNT? actually 0=x86 9=amd64 12=arm 13=arm64? use 9/12/5)

    # module list
    if MT_MODULE_LIST in streams:
        srva, _ = streams[MT_MODULE_LIST]
        n = read_u32(buf, srva)
        off = srva + 4
        for i in range(n):
            base = read_u64(buf, off)
            size = read_u32(buf, off + 8)
            name_rva = read_u32(buf, off + 20)
            out["modules"].append((base, size, cstr(buf, name_rva)))
            off += 108

    # thread list
    if MT_THREAD_LIST in streams:
        srva, _ = streams[MT_THREAD_LIST]
        n = read_u32(buf, srva)
        out["nthreads"] = n

    # exception stream
    exc = None
    if MT_EXCEPTION in streams:
        srva, _ = streams[MT_EXCEPTION]
        tid = read_u32(buf, srva)
        # MINIDUMP_EXCEPTION starts at srva+8
        eo = srva + 8
        code = read_u32(buf, eo)
        flags = read_u32(buf, eo + 4)
        record = read_u64(buf, eo + 8)
        address = read_u64(buf, eo + 16)
        nparams = read_u32(buf, eo + 24)
        params = []
        for i in range(min(nparams, 15)):
            params.append(read_u64(buf, eo + 32 + i * 8))
        # context descriptor at eo + 152
        ctx_size = read_u32(buf, eo + 152)
        ctx_rva = read_u32(buf, eo + 156)
        regs = {}
        if ctx_rva and ctx_size:
            # x64 CONTEXT: Rip at offset 0xF8, Rsp at 0x98, etc. (see X64_REG_NAMES)
            # Offset of each register = 8 * index within CONTEXT (after the first 6 pointers... )
            # Standard x64 CONTEXT layout offsets:
            off_rip = 0xF8
            off_rsp = 0x98
            off_rbp = 0xA0
            off_rax = 0x78
            off_rcx = 0x80
            off_rdx = 0x88
            off_rbx = 0x90
            off_rsi = 0xA8
            off_rdi = 0xB0
            regs["Rip"] = read_u64(buf, ctx_rva + off_rip)
            regs["Rsp"] = read_u64(buf, ctx_rva + off_rsp)
            regs["Rbp"] = read_u64(buf, ctx_rva + off_rbp)
            regs["Rax"] = read_u64(buf, ctx_rva + off_rax)
            regs["Rcx"] = read_u64(buf, ctx_rva + off_rcx)
            regs["Rdx"] = read_u64(buf, ctx_rva + off_rdx)
            regs["Rbx"] = read_u64(buf, ctx_rva + off_rbx)
            regs["Rsi"] = read_u64(buf, ctx_rva + off_rsi)
            regs["Rdi"] = read_u64(buf, ctx_rva + off_rdi)
            # First 6 parameters P1Home..P6Home at offsets 0x00..0x28
            for i in range(6):
                regs[f"P{i+1}Home"] = read_u64(buf, ctx_rva + i * 8)
        exc = {
            "tid": tid,
            "code": code,
            "flags": flags,
            "record": record,
            "address": address,
            "nparams": nparams,
            "params": params,
            "regs": regs,
            "ctx_size": ctx_size,
        }

    # report
    print(f"== {path}")
    print(f"  streams={sorted(streams.keys())} threads={out.get('nthreads')} modules={len(out['modules'])}")
    if exc:
        print(f"  EXCEPTION tid={exc['tid']} code=0x{exc['code']:08X} flags=0x{exc['flags']:08X} addr=0x{exc['address']:016X} nparams={exc['nparams']}")
        for i, p in enumerate(exc["params"]):
            print(f"    param[{i}] = 0x{p:016X}")
        # map address to module
        for base, size, name in out["modules"]:
            if base <= exc["address"] < base + size:
                print(f"    -> module: {name}")
                print(f"    -> RVA: 0x{exc['address'] - base:X}")
                break
        else:
            print("    -> address not inside any listed module")
        print(f"  regs: " + " ".join(f"{k}=0x{v:X}" for k, v in exc["regs"].items()))
    else:
        print("  NO EXCEPTION STREAM")


for p in sys.argv[1:]:
    try:
        parse(p)
    except Exception as e:
        print(f"== {p}\n  ERROR: {e!r}")
