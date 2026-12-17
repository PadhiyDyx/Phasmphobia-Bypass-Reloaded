#!/usr/bin/env python3
"""Convert Il2CppDumper's script.json into the project's C++ appdata header.

Inputs (repo-relative):
  tooling/output/script.json        raw Il2CppDumper dump (gitignored; regenerate
                                    with tooling/regenerate.ps1)
  tooling/output/build-record.json  provenance written by tooling/regenerate.ps1
  tooling/symbols.txt               optional seed: base function names whose
                                    overloads must always be emitted (# comments)
  appdata/il2cpp-functions.h        optional legacy Il2CppInspector dump, used
                                    only to report stale symbols during migration

Outputs:
  appdata/il2cpp-generated.h        IL2CPP core types + forward declarations
                                    for every type referenced by dump
                                    signatures (tracked in git)
  appdata/il2cpp-generated-symbols.inc
                                    raw DO_APP_FUNC lines for every symbol
                                    referenced by user/ + framework/ code plus
                                    the seed families (tracked in git)
  tooling/symbol-map.tsv            full address <-> symbol map for ALL methods
                                    (tracked in git)

Symbol naming: Il2CppDumper's own sanitized function name from the signature
(every non-alphanumeric character replaced with '_'). Overloads of the same
name get deterministic '_2', '_3', ... suffixes in script.json file order.

By-value non-primitive parameters/returns: the method is skipped unless its
type is one of the hand-defined core types in the emitted header; the skip is
recorded in symbol-map.tsv. Pointers and primitives always pass through.

Usage:
  python tooling/convert.py          # filtered emission (default)
  python tooling/convert.py --all    # emit every symbol (debug/inspection)
"""

import argparse
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT_JSON = os.path.join(REPO, "tooling", "output", "script.json")
BUILD_RECORD = os.path.join(REPO, "tooling", "output", "build-record.json")
HEADER_OUT = os.path.join(REPO, "appdata", "il2cpp-generated.h")
SYMBOLS_INC_OUT = os.path.join(REPO, "appdata", "il2cpp-generated-symbols.inc")
MAP_OUT = os.path.join(REPO, "tooling", "symbol-map.tsv")
SEED_FILE = os.path.join(REPO, "tooling", "symbols.txt")
LEGACY_HEADER = os.path.join(REPO, "appdata", "il2cpp-functions.h")

SCAN_DIRS = ("user", "framework")
SCAN_EXTS = (".cpp", ".h", ".hpp", ".c", ".inl")

# Signature shape produced by Il2CppDumper for every ScriptMethod entry.
SIG_RE = re.compile(
    r"^(?P<ret>.+?)\s+(?P<fn>[A-Za-z_][A-Za-z0-9_]*)\s*\((?P<params>.*)\);\s*$"
)
TOKEN_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]{2,}")

PRIMITIVES = {
    "void", "bool", "char", "wchar_t", "char16_t", "char32_t",
    "int8_t", "uint8_t", "int16_t", "uint16_t", "int32_t", "uint32_t",
    "int64_t", "uint64_t", "float", "double",
    "intptr_t", "uintptr_t", "size_t",
}

# Types fully defined by the hand-written core block of the generated header.
CORE_DEFINED = {
    "Il2CppObject", "String__Fields", "System_String_o", "Il2CppString",
    "System_Byte_array",
    # State-machine struct of the SelfReport detection subsystem (task 3.3):
    # by-value `this` of ഹഺഞടജഥറജഭ.ധലഥറയഥഢപ\$\$MoveNext must be defined
    # so the MoveNext symbol can be emitted.
    "____________________28_o",
}

CORE_TYPES_BLOCK = r"""// ---- IL2CPP core runtime types (hand-written minimal set) ----------------
// Layouts mirror the legacy Il2CppInspector appdata definitions so existing
// user-code patterns keep compiling. Only these types may appear BY VALUE in
// generated signatures; every other type is forward-declared below and may
// appear only by pointer.

typedef struct Il2CppClass Il2CppClass;
typedef struct MethodInfo MethodInfo;
typedef struct MonitorData MonitorData;
typedef struct Il2CppArrayBounds Il2CppArrayBounds;
typedef uintptr_t il2cpp_array_size_t;

struct Il2CppObject {
    Il2CppClass* klass;
    MonitorData* monitor;
};

struct String__Fields {
    int32_t m_stringLength;
    uint16_t m_firstChar;
};

// Il2CppDumper names System.String "System_String_o". The String alias keeps
// the legacy user-code spelling type-compatible with generated signatures.
struct System_String_o {
    Il2CppClass* klass;
    MonitorData* monitor;
    String__Fields fields;
};
typedef struct System_String_o String;

// Same memory layout as System_String_o under the legacy spelling, for
// reading string contents: ((Il2CppString*)str)->chars / ->length.
struct Il2CppString {
    Il2CppObject object;
    int32_t length;
    uint16_t chars[32];
};

struct System_Byte_array;
typedef struct System_Byte_array Byte__Array;

// Il2CppDumper type #28: the SelfReport detection state-machine struct
// (ഹഺഞടജഥറജഭ.ധലഥറയഥഢപസ, dump.cs:80306-80330). Field offsets from the
// dump: <>1__state 0x0, <>t__builder 0x8, reason 0x20, <>u__1 0x28.
struct ____________________28_o {
    int32_t state;              // 0x0  <>1__state
    char builder[0x18];         // 0x8  <>t__builder
    System_String_o* reason;    // 0x20 detection string
    void* awaiter;              // 0x28 <>u__1
};
"""


def die(msg):
    sys.stderr.write("convert.py: error: %s\n" % msg)
    sys.exit(1)


def parse_type(token):
    """Return (type_name, is_pointer, is_const) for a signature type token."""
    t = token.strip()
    is_const = False
    if t.startswith("const "):
        is_const = True
        t = t[len("const "):].strip()
    is_pointer = t.endswith("*")
    return t.rstrip("*"), is_pointer, is_const


def split_params(params_str):
    """Split a parameter list on top-level commas (Il2CppDumper types contain
    no nested parentheses or commas)."""
    params_str = params_str.strip()
    if params_str == "" or params_str == "void":
        return []
    return [p for p in params_str.split(",")]


def type_of_param(param):
    """Extract the type token of one parameter; returns '' if unparseable."""
    param = param.strip()
    if not param:
        return ""
    # Type is the leading token(s) up to the parameter name (or end).
    parts = param.split()
    # e.g. "System_String_o* path" -> parts[0]; "const MethodInfo* method";
    # "uint8_t " (unnamed) -> parts[0]; "const MethodInfo_5281E0* method".
    idx = 0
    if parts[0] == "const":
        idx = 1
    if idx >= len(parts):
        return ""
    return parts[idx]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--all", action="store_true",
                    help="emit every symbol instead of referenced+seed only")
    args = ap.parse_args()

    if not os.path.isfile(SCRIPT_JSON):
        die("missing %s - run tooling/regenerate.ps1 first" % SCRIPT_JSON)

    sys.stderr.write("convert.py: loading %s ...\n" % SCRIPT_JSON)
    with open(SCRIPT_JSON, encoding="utf-8") as f:
        data = json.load(f)
    methods = data["ScriptMethod"]
    sys.stderr.write("convert.py: %d methods\n" % len(methods))

    # ---- Pass 1: parse every method, assign deterministic symbols ----------
    records = []          # (addr, name, ret, fn, params_str, symbol, base_fn)
    fn_counts = {}
    used_symbols = set()
    bad_sigs = 0
    for m in methods:
        addr = m["Address"]
        name = m["Name"]
        sig = m.get("Signature") or ""
        match = SIG_RE.match(sig)
        if not match:
            bad_sigs += 1
            symbol = None
            records.append((addr, name, None, None, None, symbol, name))
            continue
        fn = match.group("fn")
        base_fn = fn
        if fn not in fn_counts:
            fn_counts[fn] = 0
        fn_counts[fn] += 1
        # Deterministic overload suffix; guarantee uniqueness even when a base
        # name already ends in _N.
        symbol = fn
        k = 2
        while symbol in used_symbols:
            symbol = "%s_%d" % (fn, k)
            k += 1
        used_symbols.add(symbol)
        records.append((addr, name, match.group("ret"), fn,
                        match.group("params"), symbol, base_fn))
    if bad_sigs:
        die("%d signatures did not match the expected shape" % bad_sigs)

    all_symbols = set(r[5] for r in records if r[5] is not None)
    collisions = sum(1 for r in records if r[5] != r[6])
    sys.stderr.write("convert.py: %d symbols, %d with overload suffixes\n"
                     % (len(all_symbols), collisions))

    # ---- Pass 2: collect every type name used anywhere in the dump ---------
    all_types = set()
    for _, _, ret, _, params, _, _ in records:
        if ret is None:
            continue
        ret_name, _, _ = parse_type(ret)
        if ret_name not in PRIMITIVES and ret_name:
            all_types.add(ret_name)
        for p in split_params(params):
            t = type_of_param(p)
            if not t:
                continue
            tname, _, _ = parse_type(t)
            if tname not in PRIMITIVES and tname:
                all_types.add(tname)

    # ---- Pass 3: decide what to emit --------------------------------------
    # (a) symbols referenced by user/ + framework/ code
    referenced = {}   # symbol -> [files]
    scan_files = []
    for d in SCAN_DIRS:
        root = os.path.join(REPO, d)
        for dirpath, _dirnames, filenames in os.walk(root):
            for fn in filenames:
                if fn.endswith(SCAN_EXTS):
                    scan_files.append(os.path.join(dirpath, fn))
    file_tokens = {}
    for path in scan_files:
        with open(path, encoding="utf-8", errors="replace") as f:
            toks = set(TOKEN_RE.findall(f.read()))
        file_tokens[path] = toks
        for t in toks:
            if t in all_symbols:
                referenced.setdefault(t, []).append(path)

    # (b) seed families from tooling/symbols.txt
    seeded = set()
    seed_missing = []
    if os.path.isfile(SEED_FILE):
        with open(SEED_FILE, encoding="utf-8") as f:
            for line in f:
                line = line.split("#", 1)[0].strip()
                if not line:
                    continue
                family = set(r[5] for r in records if r[5] and r[6] == line)
                if family:
                    seeded |= family
                else:
                    seed_missing.append(line)
    else:
        sys.stderr.write("convert.py: note: no %s (seed families empty)\n"
                         % SEED_FILE)

    emit = set(referenced) | seeded
    if args.all:
        emit = set(all_symbols)

    # (c) legacy-symbol report (migration aid): symbols used by old code that
    # the new dump does not provide.
    legacy_missing = {}
    if os.path.isfile(LEGACY_HEADER):
        with open(LEGACY_HEADER, encoding="utf-8", errors="replace") as f:
            legacy_syms = set()
            for line in f:
                if not line.startswith("DO_APP_FUNC"):
                    continue
                fields = line.split(",")
                for i in range(len(fields) - 1):
                    if fields[i + 1].strip().startswith("("):
                        cand = fields[i].strip()
                        if re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", cand):
                            legacy_syms.add(cand)
                        break
        for sym in legacy_syms:
            for path, toks in file_tokens.items():
                if sym in toks and sym not in emit:
                    legacy_missing.setdefault(sym, []).append(path)

    # ---- Pass 4: emit header + map -----------------------------------------
    header_lines = []
    map_lines = ["address\tname\tsymbol\tnote"]
    emitted = 0
    skipped_by_value = {}   # type -> count
    referenced_skipped = []

    # Provenance comment.
    record = {}
    if os.path.isfile(BUILD_RECORD):
        with open(BUILD_RECORD, encoding="utf-8-sig") as f:
            record = json.load(f)
    header_lines.append("// appdata/il2cpp-generated.h - GENERATED FILE; DO NOT EDIT.")
    header_lines.append("// Regenerate with: python tooling\\convert.py")
    if record:
        header_lines.append(
            "// Source: tooling\\output\\script.json - Il2CppDumper v6.7.46, Steam appid %s,"
            " buildid %s, global-metadata version %s, generated %s."
            % (record.get("steam_appid", "?"), record.get("steam_buildid", "?"),
               record.get("metadata_version", "?"),
               record.get("generated_at_utc", "?")))
    else:
        header_lines.append("// Source: tooling\\output\\script.json (build-record.json"
                            " not found; provenance unknown).")
    header_lines.append("// Include this header for the types, then include")
    header_lines.append("// il2cpp-generated-symbols.inc with DO_APP_FUNC defined:")
    header_lines.append("// il2cpp-appdata.h wraps the .inc in namespace app (extern")
    header_lines.append("// declarations); il2cpp-init.cpp includes it inside")
    header_lines.append("// init_il2cpp() (pointer assignments).")
    header_lines.append("")

    # Core types + forward declarations (guarded: identical on every include).
    header_lines.append("#ifndef PHASBYPASS_IL2CPP_GENERATED_TYPES")
    header_lines.append("#define PHASBYPASS_IL2CPP_GENERATED_TYPES")
    header_lines.append("")
    header_lines.append("#include <cstdint>")
    header_lines.append("")
    header_lines.append(CORE_TYPES_BLOCK.rstrip("\n"))
    header_lines.append("")
    # Forward declarations for every type referenced by any dump signature
    # (so user code may reference any dump type by pointer), minus the types
    # the core block defines. Inside the guard so a second include pass
    # (il2cpp-init.cpp) does not re-emit them.
    fwd = sorted(t for t in all_types if t not in CORE_DEFINED)
    header_lines.append("// ---- Forward declarations (every type used by dump signatures) ----")
    for t in fwd:
        header_lines.append("struct %s;" % t)
    header_lines.append("")
    header_lines.append("#endif // PHASBYPASS_IL2CPP_GENERATED_TYPES")
    header_lines.append("")

    # Symbol declarations, in script.json order, in the separate .inc file.
    # No namespace wrapper here: consumers wrap it (namespace app { } in
    # il2cpp-appdata.h; plain function scope in il2cpp-init.cpp).
    symbols_lines = []
    symbols_lines.append("// appdata/il2cpp-generated-symbols.inc - GENERATED FILE; DO NOT EDIT.")
    symbols_lines.append("// Regenerate with: python tooling\\convert.py")
    symbols_lines.append("// Raw DO_APP_FUNC lines (script.json order). No include guard: the")
    symbols_lines.append("// file is re-included on demand with DO_APP_FUNC defined (extern")
    symbols_lines.append("// declarations in il2cpp-appdata.h; assignments in il2cpp-init.cpp).")
    symbols_lines.append("")
    for addr, name, ret, fn, params, symbol, base_fn in records:
        if symbol is None:
            map_lines.append("%d\t%s\t%s\tbad signature" % (addr, name, ""))
            continue
        if symbol not in emit:
            map_lines.append("%d\t%s\t%s\t" % (addr, name, symbol))
            continue
        # Validate types: by-value non-primitives must be core-defined.
        skip_type = None
        ret_name, ret_ptr, _ = parse_type(ret)
        if not ret_ptr and ret_name not in PRIMITIVES and ret_name not in CORE_DEFINED:
            skip_type = ret_name
        if skip_type is None:
            for p in split_params(params):
                t = type_of_param(p)
                if not t:
                    continue
                tname, tptr, _ = parse_type(t)
                if not tptr and tname not in PRIMITIVES and tname not in CORE_DEFINED:
                    skip_type = tname
                    break
        if skip_type is not None:
            note = "skipped: by-value %s not defined" % skip_type
            skipped_by_value[skip_type] = skipped_by_value.get(skip_type, 0) + 1
            if symbol in referenced:
                referenced_skipped.append((symbol, skip_type))
            map_lines.append("%d\t%s\t%s\t%s" % (addr, name, symbol, note))
            continue
        symbols_lines.append("DO_APP_FUNC(0x%08X, %s, %s, (%s));"
                             % (addr, ret, symbol, params.strip()))
        emitted += 1
        map_lines.append("%d\t%s\t%s\t" % (addr, name, symbol))
    symbols_lines.append("")
    symbols_lines.append("// %d symbols emitted (of %d in the dump)."
                         % (emitted, len(records)))

    with open(HEADER_OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(header_lines))
    with open(SYMBOLS_INC_OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(symbols_lines))
    with open(MAP_OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(map_lines) + "\n")

    # ---- Report --------------------------------------------------------------
    print("emitted symbols      : %d (of %d methods)" % (emitted, len(records)))
    print("forward declarations : %d" % len(fwd))
    print("header               : %s (%d bytes)"
          % (HEADER_OUT, os.path.getsize(HEADER_OUT)))
    print("symbols .inc         : %s (%d bytes)"
          % (SYMBOLS_INC_OUT, os.path.getsize(SYMBOLS_INC_OUT)))
    print("symbol map           : %s (%d bytes, %d rows)"
          % (MAP_OUT, os.path.getsize(MAP_OUT), len(map_lines) - 1))
    if skipped_by_value:
        print("skipped by-value     : %d methods" % sum(skipped_by_value.values()))
        for t, n in sorted(skipped_by_value.items(), key=lambda kv: -kv[1])[:10]:
            print("    %-60s %d" % (t, n))
    if referenced_skipped:
        print("referenced but SKIPPED (by-value type undefined):")
        for sym, t in referenced_skipped:
            print("    %s  (by-value %s)" % (sym, t))
    if legacy_missing:
        print("stale legacy symbols referenced by code but absent"
              " from the new dump (%d):" % len(legacy_missing))
        for sym in sorted(legacy_missing):
            files = ", ".join(os.path.relpath(p, REPO).replace("\\", "/")
                              for p in legacy_missing[sym][:3])
            print("    %s  <- %s" % (sym, files))
    if seed_missing:
        print("seed families not found in the dump:")
        for s in seed_missing:
            print("    %s" % s)
    print("referenced symbols found in dump: %d" % len(set(referenced) & emit))
    print("seeded symbols emitted: %d" % len(seeded & emit))


if __name__ == "__main__":
    main()