# Tooling — artifact regeneration

This directory holds everything needed to regenerate the project's Il2Cpp
metadata artifacts from the installed Phasmophobia game, and the scripts that
convert them into the headers the DLL project compiles against.

## Tool versions

| Tool | Version | Notes |
|---|---|---|
| Il2CppDumper | v6.7.46 (win-x64, self-contained) | Vendored at `tooling/il2cppdumper/`. Source: <https://github.com/Perfare/Il2CppDumper/releases/tag/v6.7.46> (asset `Il2CppDumper-win-v6.7.46.zip`). Supports global-metadata v31 (Unity 6). Il2CppInspector 2021.1 — the tool this project was originally generated with — cannot read v31 and is no longer used. |
| Python | 3.9+ | Only needed for the header converter (`convert.py`), not for dumping. |

The vendored copy has one local modification: `il2cppdumper/config.json` sets
`"RequireAnyKey": false` so the tool exits cleanly when run from a script
instead of waiting for a keypress.

## Regenerating the dumps

Prerequisite: the game is installed (default path
`C:\Program Files (x86)\Steam\steamapps\common\Phasmophobia`; the script
auto-detects the Steam install from the registry when present).

Run from the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File tooling\regenerate.ps1
```

What it does:

1. Resolves the Steam build id from `appmanifest_739630.acf`.
2. Deletes and recreates `tooling/output/` (dumps are deterministic per game
   build, so re-running always reproduces the same artifacts).
3. Runs `tooling\il2cppdumper\Il2CppDumper.exe` against:
   - `<GameDir>\GameAssembly.dll`
   - `<GameDir>\Phasmophobia_Data\il2cpp_data\Metadata\global-metadata.dat`
4. Verifies `dump.cs`, `script.json`, `stringliteral.json`, and `il2cpp.h`
   were produced, and that Il2CppDumper reported `Done!`.
5. Writes `tooling/output/build-record.json` recording the Steam build id
   (27241650 for the currently supported build), the global-metadata version
   (31), tool version, input sizes, and timestamps — so stale artifacts are
   distinguishable from current ones.

Optional parameters: `-GameDir <path>` and `-OutputDir <path>` override the
defaults.

### Output mapping

`tooling/output/` is gitignored raw-dump territory. Nothing in the build
consumes it directly:

| Artifact | Consumed by |
|---|---|
| `script.json` (182 MB) | `tooling/convert.py` → generated header `appdata/il2cpp-generated.h` + symbol file `appdata/il2cpp-generated-symbols.inc` + `tooling/symbol-map.tsv` (see below) |
| `dump.cs` (61 MB) | Static analysis only (finding hook candidates); never compiled |
| `il2cpp.h` (66 MB) | Reference type layouts only; never compiled |
| `stringliteral.json` | Static analysis (searching for mod-related string literals) |
| `DummyDll/` | Reference only |
| `build-record.json` | Human-readable record of which game build the artifacts came from |

## Converting `script.json` to the compiled header

The DLL does not parse `script.json` at build or load time. The converter
turns it into tracked, compilable artifacts:

```powershell
python tooling\convert.py          # filtered emission (default)
python tooling\convert.py --all    # emit every symbol (debug/inspection)
```

It reads `tooling/output/script.json` and writes:

- `appdata/il2cpp-generated.h` — the core IL2CPP type definitions
  (`Il2CppObject`, `System_String_o`/`String`, `String__Fields`,
  `System_Byte_array`, …) plus forward declarations for every other type,
  under the `PHASBYPASS_IL2CPP_GENERATED_TYPES` include guard. Contains no
  `DO_APP_FUNC` lines. Tracked in git; regenerate rather than edit.
- `appdata/il2cpp-generated-symbols.inc` — raw `DO_APP_FUNC` lines: sanitized
  C++ identifier → RVA offset from the `GameAssembly.dll` base. No include
  guard: consumers re-include it on demand with `DO_APP_FUNC` defined (see
  "Include protocol" below). Tracked in git; regenerate rather than edit.
- `tooling/symbol-map.tsv` — full-coverage mapping of every method in the
  dump: `address <TAB> original name <TAB> sanitized symbol <TAB> note`.
  Tracked in git; kept so dumps stay diffable across game updates and so the
  original (obfuscated) names can be recovered by grepping the map.

Details that matter when reading the outputs:

- **Symbol names** are Il2CppDumper's own sanitized function names from each
  signature (every non-alphanumeric character — including `$`, `.`, `<`, and
  obfuscated non-ASCII letters — becomes `_`). Overloads of the same name get
  deterministic `_2`, `_3`, … suffixes in `script.json` file order.
- **Emission is filtered**: only symbols referenced by identifiers in `user/`
  and `framework/` sources, plus the seed families listed in
  `tooling/symbols.txt` (one base name per line; every overload of a listed
  name is emitted), are written to the `.inc`. `--all` emits everything.
  The converter reports symbols referenced by code that the new dump does not
  provide (stale hook targets after a game update).
- **By-value non-primitive parameters/returns** are skipped unless the type is
  one of the core types defined in the generated header (`Il2CppObject`,
  `System_String_o`/`String`, `Il2CppString`, `String__Fields`,
  `System_Byte_array`); every skipped method is recorded in the map's `note`
  column. Pointers and primitives always pass through.
- **Include protocol**: `il2cpp-generated.h` carries the guarded types block
  and is included once per TU (by `il2cpp-appdata.h`). The `.inc` has no guard
  and is included twice with different `DO_APP_FUNC` macros — once wrapped in
  `namespace app` with `DO_APP_FUNC(a, r, n, p) extern r (*n) p` for the
  extern declarations (`framework/il2cpp-appdata.h`), once at file scope with
  `DO_APP_FUNC(a, r, n, p) r (*n) p` for the storage definitions and once
  again inside `init_il2cpp()` for the assignments
  (`framework/il2cpp-init.cpp`). The generated symbols live in `namespace
  app`; `init_il2cpp()` does `using namespace app;` and assigns through
  `n = (r (*) p)(baseAddress + a)`.
- **Verification** (used during development): compile a small TU standalone
  with the project's MSVC toolset —

  ```cpp
  #include "il2cpp-generated.h"              // types block, guarded
  #define DO_APP_FUNC(a, r, n, p) extern r (*n) p
  namespace app {
  #include "il2cpp-generated-symbols.inc"    // symbol lines
  }
  ```

  …with `cl /nologo /Zs /TP /I appdata <tu.cpp>` (syntax check only).

## Applying a future game update

1. Let Steam update the game.
2. Run `tooling\regenerate.ps1` — check the new Steam build id / metadata
   version in `tooling/output/build-record.json`.
3. Run `python tooling\convert.py` to refresh `appdata/il2cpp-generated.h`
   and `appdata/il2cpp-generated-symbols.inc`.
4. Rebuild the x64 DLL. Symbols that disappeared will fail to compile by
   name; for any hook target that moved, re-run the detection-surface
   rediscovery: re-locate each hooked class/method in the fresh
   `tooling/output/dump.cs` (obfuscated names stay stable within a build
   series; match by class nesting and method signature) and update its RVA in
   `user/main.cpp` and the manual `DO_APP_FUNC` lines, then confirm at launch
   via `bypass-log.txt` that the installed hooks fire and drop the ones that
   never do.
