# PhasBypass

A small Windows DLL that disables the mod-detection checks in **Phasmophobia**, so
mod loaders and mods (MelonLoader, BepInEx/Doorstop) run without the game's
anti-mod routine interfering — no crashes on launch, no silent exits, no
"unmodified game" gates.

This is a maintained fork of [LelouBil/PhasBypass](https://github.com/LelouBil/PhasBypass),
updated for current Phasmophobia builds and verified with MelonLoader v0.7.2.

## How it works

The DLL is deployed as **`winhttp.dll`** in the game root. It is a proxy DLL:
it forwards the eleven WinHttp API exports to the real
`C:\Windows\System32\winhttp.dll` (so HTTP keeps working) while loading as the
game's winhttp proxy. Once loaded, it hooks the game's Il2Cpp functions:

- **Detection completion path gated.** The mod check runs as an async state
  machine (`CloudEvents.SelfReport`). On failure its continuation calls
  `UnityEngine.Diagnostics.Utils.ForceCrash` and `Application.Quit`, which on
  current builds aborts the process (SIGABRT) or exits cleanly. While inside the
  detection state machine, those four call sites are suppressed, so detection
  can no longer crash or quit the game.
- **Splash screen branch patched.** `SplashScreen.Start` diverts to a dead-end
  path (a wait condition that never completes) on current builds; the DLL
  NOP-patches that branch at load so the coroutine path runs and the main menu
  loads.
- **Mod-artifact probes filtered.** `File.Exists` / `Directory.Exists` checks
  for mod-loader artifacts (`version.dll`, `winhttp.dll`, `winmm.dll`,
  `PhasBypass.dll`, `Bypass.dll`, `OnlineFix64.dll`, `PhotonBridge.dll`,
  MelonLoader folders) are logged and answered as if no mods were present.
- **Everything is logged.** Every hooked call is written to `bypass-log.txt`
  next to the game executable — hook installation, detection calls, and
  filtered probes. Use it to verify what the bypass is doing.

## Compatibility

| Component | Version |
|---|---|
| Phasmophobia | 0.21.0.1, Steam build **27241650** (Unity 6000.0.71f1) |
| Mod loader | MelonLoader **v0.7.2** (IL2CPP variant, doorstop `version.dll`) — verified coexisting |
| Other loaders | BepInEx / Doorstop supported upstream |

Verified working with the mods by *TheFridge* (CustomGhosts, GhostBookOrderMod,
ModManager) loaded through MelonLoader while the bypass is active.

Il2Cpp hook addresses are build-specific: when Phasmophobia updates, the
generated headers in `appdata/` must be regenerated (see below).

## Building

Requirements:

- Windows x64
- Visual Studio 2022 with the C++ workload (Build Tools is enough), or the
  standalone MSBuild from Build Tools
- NuGet restore for **Detours 4.0.1** (declared in `packages.config`; Visual
  Studio restores it automatically, otherwise run `nuget restore` or
  `msbuild -t:restore`)

Build from the repository root:

```bat
msbuild IL2CppDLL.vcxproj /p:Configuration=Release /p:Platform=x64
```

Output: `x64\Release\PhasBypass-Reloaded.dll`. Add `/p:OutDir=<folder>\` to place the
result in a custom (e.g. fresh) folder instead.

The DLL carries a version resource matching the targeted Phasmophobia build:
file/product version **0.21.0.1**. Bump [`version.rc`](version.rc) when
retargeting a new game build.

### Regenerating Il2Cpp metadata (after a game update)

The headers the project compiles against (`appdata/`) are generated from the
installed game with a vendored Il2CppDumper plus Python converters.
See [`tooling/README.md`](tooling/README.md) for the full chain
(`regenerate.ps1` → `parse_dump.py`/`convert.py` → `appdata/`).
The raw dump (`tooling/output/dump.cs`) is kept in the repository as a
reference; everything else under `tooling/output/` is regenerated.

## Installing and using

**Install order matters: MelonLoader first, bypass second.** The MelonLoader
installer replaces the game's proxy DLLs, including `winhttp.dll` — the file
the bypass is deployed as. A bypass installed *before* MelonLoader is
overwritten or removed by it, so always put the bypass in last (or re-copy it
after any MelonLoader (re)installation).

1. (Optional, first) Install MelonLoader v0.7.2 (IL2CPP) into the game folder
   and put mod DLLs into `<game>\Mods`.
2. Copy `x64\Release\PhasBypass-Reloaded.dll` into the game folder
   (`<Steam>\steamapps\common\Phasmophobia\`) as **`winhttp.dll`**, replacing
   the existing file (keep a backup of whatever was there, e.g. as
   `winhttp.dll.orig`). This must happen **after** the MelonLoader
   installation.
3. Launch the game. The main menu should load normally.
4. Verify in `bypass-log.txt` (written next to the game executable): it should
   list the installed hooks and the filtered mod-artifact probes. The bypass
   and MelonLoader coexist: MelonLoader loads through its doorstop
   `version.dll`, the bypass through `winhttp.dll`.

**Uninstall:** remove (or restore) `winhttp.dll` in the game folder.

## Repository layout

| Path | Contents |
|---|---|
| `user/main.cpp` | The bypass hooks and logic |
| `framework/` | DLL entry point, Il2Cpp initialization, winhttp export proxy |
| `appdata/` | Generated Il2Cpp headers/symbols the project compiles against |
| `tooling/` | Il2CppDumper, dump converters, regeneration scripts (see its README) |
| `IL2CppDLL.vcxproj`, `PhasBypass.sln`, `packages.config` | Build definition |

## License and credits

GPL-3.0 — see [LICENSE](LICENSE). Upstream project: LelouBil/PhasBypass.
Mods used for verification by TheFridge.
