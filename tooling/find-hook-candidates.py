#!/usr/bin/env python3
# tooling/find-hook-candidates.py - static candidate search (design D3 pass 1)
#
# Searches tooling/output/script.json for the API families the old build
# hooked, cross-checks tooling/output/stringliteral.json for mod-related
# literals, scans tooling/output/dump.cs for evidence tokens, and prints a
# markdown candidate list on stdout (or --out FILE).
#
# Every candidate RVA is cross-checked against tooling/symbol-map.tsv (which
# convert.py derives from the same script.json), satisfying task 3.1's
# "verify every candidate RVA exists in script.json".
#
# Usage: python tooling/find-hook-candidates.py [--out FILE]

import argparse
import io
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT_JSON = os.path.join(REPO, "tooling", "output", "script.json")
MAP_TSV = os.path.join(REPO, "tooling", "symbol-map.tsv")
LITERALS = os.path.join(REPO, "tooling", "output", "stringliteral.json")
DUMP_CS = os.path.join(REPO, "tooling", "output", "dump.cs")
BUILD_RECORD = os.path.join(REPO, "tooling", "output", "build-record.json")

# Same shape as convert.py's SIG_RE: "ret Qualified_Fn_Name (params);"
SIG_RE = re.compile(
    r"^(?P<ret>.+?)\s+(?P<fn>[A-Za-z_][A-Za-z0-9_]*)\s*\((?P<params>.*)\);\s*$"
)

# Mod-related literals from the OLD build's detection surface (user/main.cpp
# comments + design.md): process names, artifact names, mod-loader names.
LITERAL_TOKENS = [
    "MelonLoader", "melonthrash", "BepInEx", "modconfig", "loader.exe",
    "launcher.exe", "coolphobia", "sharpmonoinjector", "cheatengine",
    "fiddler", "dnspy", "ollydbd", "Plugins", "BepInEx", "doorstop",
    "unity default resources", "global-metadata",
]

# dump.cs evidence tokens (call-site / declaration evidence for the families).
DUMP_TOKENS = [
    "GetModuleHandle", "CreateToolhelp32Snapshot", "Process32First",
    "Process32Next", "GetProcessesByName", "GetProcesses", "MelonLoader",
    "BepInEx", "modconfig", "File::Exists", "Directory::Exists",
    "GetFiles",
]


def die(msg):
    sys.stderr.write("find-hook-candidates.py: error: %s\n" % msg)
    sys.exit(1)


def hex_rva(addr):
    return "0x%08X" % addr


def family_of(fn, name):
    """Classify one method into a candidate family (or None)."""
    if not fn:
        return None
    if fn.startswith("System_IO_File__"):
        return "io_file"
    if fn.startswith("System_IO_Directory__"):
        return "io_directory"
    if fn.startswith("System_IO_FileInfo__") or fn.startswith("System_IO_DirectoryInfo__"):
        return "io_info"
    if fn.startswith("System_Diagnostics_Process__"):
        return "process"
    if fn.startswith("System_Diagnostics_"):
        return "diagnostics_other"
    low_name = name.lower()
    if "getmodulehandle" in low_name or "getmodulehandle" in fn.lower():
        return "module_handle"
    for tok in ("createtoolhelp32snapshot", "process32first", "process32next",
                "module32first", "module32next", "enumprocesses"):
        if tok in low_name:
            return "native_enum"
    if fn.startswith("System_String__"):
        base = fn.split("__")[-1]
        if (base.startswith("Compare") or base.startswith("op_Equality")
                or base.startswith("Equals") or base.startswith("StartsWith")
                or base.startswith("EndsWith") or base.startswith("Contains")
                or base.startswith("IndexOf") or base.startswith("Split")
                or base.startswith("Replace") or base.startswith("Trim")):
            return "string_cmp"
    if fn.startswith("UnityEngine_Application__") and "Quit" in fn:
        return "application_quit"
    if fn.startswith("System_Array__") and ("IndexOf" in fn or "LastIndexOf" in fn):
        return "array_search"
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", default=None, help="write markdown to FILE")
    args = ap.parse_args()

    for p in (SCRIPT_JSON, MAP_TSV, LITERALS):
        if not os.path.isfile(p):
            die("missing %s - run tooling/regenerate.ps1 first" % p)

    sys.stderr.write("find-hook-candidates.py: loading script.json ...\n")
    with io.open(SCRIPT_JSON, encoding="utf-8") as f:
        data = json.load(f)
    methods = data["ScriptMethod"]
    sys.stderr.write("find-hook-candidates.py: %d methods\n" % len(methods))

    # TSV cross-check index: addr -> list of symbols (addresses can repeat:
    # body-less/duplicate entries share RVAs in script.json).
    tsv = {}
    tsv_rows = 0
    with io.open(MAP_TSV, encoding="utf-8") as f:
        next(f)  # header
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) >= 3 and parts[0].lstrip("-").isdigit():
                tsv.setdefault(int(parts[0]), []).append(parts[2])
                tsv_rows += 1
    sys.stderr.write("find-hook-candidates.py: symbol-map.tsv rows: %d "
                     "(%d unique addresses)\n" % (tsv_rows, len(tsv)))

    # ---- Search script.json ------------------------------------------------
    families = {}          # family -> list of dicts
    all_addrs = set()
    bad_sig = 0
    for m in methods:
        addr = m["Address"]
        name = m.get("Name") or ""
        sig = m.get("Signature") or ""
        all_addrs.add(addr)
        match = SIG_RE.match(sig)
        fn = match.group("fn") if match else None
        ret = match.group("ret") if match else ""
        params = match.group("params") if match else ""
        if match is None:
            bad_sig += 1
        fam = family_of(fn or "", name)
        if fam is None:
            continue
        families.setdefault(fam, []).append({
            "addr": addr, "name": name, "fn": fn, "ret": ret,
            "params": params, "sig": sig.strip(),
        })

    # ---- Cross-check every candidate against script.json + TSV ------------
    verify_fail = []
    for fam, items in families.items():
        for it in items:
            if it["addr"] not in all_addrs:
                verify_fail.append("%s: %s not in script.json" %
                                   (fam, hex_rva(it["addr"])))
            row = tsv.get(it["addr"])
            if row is None:
                verify_fail.append("%s: %s missing from symbol-map.tsv"
                                   % (fam, hex_rva(it["addr"])))
            elif it["fn"]:
                # TSV symbols may carry convert.py's overload suffixes
                # (_2, _3…); any row matching the base name verifies.
                if not any(s == it["fn"] or s.startswith(it["fn"] + "_")
                           for s in row):
                    verify_fail.append("%s: %s symbol mismatch tsv=%r inc=%r"
                                       % (fam, hex_rva(it["addr"]), row,
                                          it["fn"]))

    # ---- Literal cross-check ------------------------------------------------
    with io.open(LITERALS, encoding="utf-8") as f:
        literals = json.load(f)
    lit_hits = {tok: [] for tok in LITERAL_TOKENS}
    for entry in literals:
        v = entry.get("value") or ""
        for tok in LITERAL_TOKENS:
            if tok.lower() in v.lower():
                lit_hits[tok].append((v, entry.get("address", "?")))

    # ---- dump.cs evidence scan ---------------------------------------------
    dump_hits = {tok: [] for tok in DUMP_TOKENS}
    dump_counts = {tok: 0 for tok in DUMP_TOKENS}
    if os.path.isfile(DUMP_CS):
        with io.open(DUMP_CS, encoding="utf-8", errors="replace") as f:
            for line in f:
                for tok in DUMP_TOKENS:
                    if tok in line:
                        dump_counts[tok] += 1
                        if len(dump_hits[tok]) < 4:
                            dump_hits[tok].append(line.strip()[:200])
    else:
        sys.stderr.write("find-hook-candidates.py: note: %s missing\n"
                         % DUMP_CS)

    # ---- Emit markdown ------------------------------------------------------
    out = []
    w = out.append
    w("# Hook candidate list (static pass)")
    w("")
    w("Generated by `tooling/find-hook-candidates.py` against the current")
    w("dump. Provenance:")
    w("")
    if os.path.isfile(BUILD_RECORD):
        with io.open(BUILD_RECORD, encoding="utf-8-sig") as f:
            rec = json.load(f)
        w("- Steam appid %s, buildid %s, global-metadata version %s"
          % (rec.get("steam_appid", "?"), rec.get("steam_buildid", "?"),
             rec.get("metadata_version", "?")))
        w("- Dump generated %s (Il2CppDumper v6.7.46)"
          % rec.get("generated_at_utc", "?"))
    w("- script.json: %d methods; symbol-map.tsv cross-check: %d rows / %d"
      " unique addresses" % (len(methods), tsv_rows, len(tsv)))
    w("")
    w("## Candidate families")
    w("")
    order = ["io_file", "io_directory", "io_info", "process",
             "diagnostics_other", "module_handle", "native_enum",
             "string_cmp", "array_search", "application_quit"]
    for fam in order:
        items = families.get(fam, [])
        w("### %s (%d)" % (fam, len(items)))
        w("")
        if not items:
            w("**ABSENT** - no methods in this family exist in the new dump.")
            w("")
            continue
        w("| RVA | dec | symbol | name | signature |")
        w("|---|---|---|---|---|")
        for it in sorted(items, key=lambda x: x["addr"]):
            sym = it["fn"] or "?"
            w("| %s | %d | `%s` | `%s` | `%s` |"
              % (hex_rva(it["addr"]), it["addr"], sym,
                 it["name"].replace("|", "\\|"),
                 it["sig"].replace("|", "\\|")))
        w("")

    w("## Verification")
    w("")
    if verify_fail:
        w("%d verification failures:" % len(verify_fail))
        for v in verify_fail:
            w("- %s" % v)
    else:
        total = sum(len(v) for v in families.values())
        w("All %d candidate RVAs exist in script.json and match their"
          " symbol-map.tsv rows (address + sanitized symbol)." % total)
    if bad_sig:
        w("")
        w("Note: %d script.json signatures did not match the expected shape"
          " (excluded from family classification)." % bad_sig)
    w("")

    w("## Mod-related literal cross-check (stringliteral.json)")
    w("")
    w("| token | hits |")
    w("|---|---|")
    for tok in LITERAL_TOKENS:
        w("| %s | %d |" % (tok, len(lit_hits[tok])))
    w("")
    for tok in LITERAL_TOKENS:
        if lit_hits[tok]:
            w("### %s (%d hits)" % (tok, len(lit_hits[tok])))
            for v, a in lit_hits[tok][:8]:
                w("- %s @ %s" % (v[:120], a))
            w("")

    w("## dump.cs evidence tokens")
    w("")
    w("| token | occurrences | sample |")
    w("|---|---|---|")
    for tok in DUMP_TOKENS:
        sample = dump_hits[tok][0] if dump_hits[tok] else ""
        w("| %s | %d | %s |" % (tok, dump_counts[tok],
                                sample.replace("|", "\\|")[:160]))
    w("")

    text = "\n".join(out) + "\n"
    if args.out:
        with io.open(args.out, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        sys.stderr.write("find-hook-candidates.py: wrote %s\n" % args.out)
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
