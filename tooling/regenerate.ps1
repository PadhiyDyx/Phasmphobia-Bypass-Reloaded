#requires -Version 5.1
<#
.SYNOPSIS
    Regenerates the Il2Cpp metadata artifacts (dump.cs, script.json, il2cpp.h,
    stringliteral.json, DummyDll/) for Phasmophobia from the installed game
    using the vendored Il2CppDumper, and writes a build-record file into the
    output directory.

.DESCRIPTION
    Runs:  Il2CppDumper.exe <GameAssembly.dll> <global-metadata.dat> <OutputDir>

    The build record (build-record.json in the output dir) captures the Steam
    build id, the global-metadata version reported by Il2CppDumper, tool
    version, input file sizes, and timestamps, so stale artifacts are
    distinguishable from current ones.

    The output dir is wiped before each run; dumps are deterministic for a
    given game build, so re-running reproduces identical artifacts.

.PARAMETER GameDir
    Phasmophobia install directory. Defaults to the standard Steam location;
    auto-detected from the Steam registry key + appmanifest when present.

.PARAMETER OutputDir
    Dump output directory. Defaults to <repo>\tooling\output.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tooling\regenerate.ps1
#>
[CmdletBinding()]
param(
    [string]$GameDir,
    [string]$OutputDir
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$DumperExe = Join-Path $PSScriptRoot "il2cppdumper\Il2CppDumper.exe"
$AppId = "739630" # Phasmophobia on Steam

if (-not $GameDir) {
    $GameDir = $null
    # Try to auto-detect via the Steam registry InstallPath + appmanifest.
    $steamReg = "HKLM:\SOFTWARE\WOW6432Node\Valve\Steam"
    if (Test-Path $steamReg) {
        $steamPath = (Get-ItemProperty $steamReg -ErrorAction SilentlyContinue).InstallPath
        if ($steamPath) {
            $candidate = Join-Path $steamPath "steamapps\common\Phasmophobia"
            if (Test-Path $candidate) { $GameDir = $candidate }
        }
    }
    if (-not $GameDir) {
        $GameDir = "C:\Program Files (x86)\Steam\steamapps\common\Phasmophobia"
    }
}
if (-not $OutputDir) {
    $OutputDir = Join-Path $PSScriptRoot "output"
}

$GameAssembly = Join-Path $GameDir "GameAssembly.dll"
$Metadata = Join-Path $GameDir "Phasmophobia_Data\il2cpp_data\Metadata\global-metadata.dat"

Write-Host "=== PhasBypass artifact regeneration (Il2CppDumper) ==="
Write-Host "GameDir : $GameDir"
Write-Host "OutDir  : $OutputDir"

foreach ($f in @($DumperExe, $GameAssembly, $Metadata)) {
    if (-not (Test-Path $f)) { throw "Required file not found: $f" }
}

# --- Resolve the Steam build id from the appmanifest -----------------------
$SteamBuildId = $null
$steamReg = "HKLM:\SOFTWARE\WOW6432Node\Valve\Steam"
if (Test-Path $steamReg) {
    $steamPath = (Get-ItemProperty $steamReg -ErrorAction SilentlyContinue).InstallPath
    if ($steamPath) {
        $manifest = Join-Path $steamPath "steamapps\appmanifest_$AppId.acf"
        if (Test-Path $manifest) {
            $m = Select-String -Path $manifest -Pattern '"buildid"\s+"(\d+)"'
            if ($m) { $SteamBuildId = $m.Matches[0].Groups[1].Value }
        }
    }
}
if (-not $SteamBuildId) {
    Write-Warning "Could not resolve Steam build id from appmanifest; recording 'unknown'."
    $SteamBuildId = "unknown"
}
Write-Host "Steam build id: $SteamBuildId"

# --- Fresh output dir -------------------------------------------------------
if (Test-Path $OutputDir) {
    Write-Host "Clearing output dir: $OutputDir"
    Remove-Item $OutputDir -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

# --- Run Il2CppDumper --------------------------------------------------------
Write-Host "Running Il2CppDumper..."
$dumpOutput = & $DumperExe $GameAssembly $Metadata $OutputDir 2>&1 | ForEach-Object { $_.ToString() }
$dumpOutput | Where-Object { $_ } | ForEach-Object { Write-Host "  $_" }

if ($LASTEXITCODE -ne 0) { throw "Il2CppDumper exited with code $LASTEXITCODE" }
if (-not ($dumpOutput -match "^Done!")) { throw "Il2CppDumper did not report 'Done!' - dump may be incomplete." }

$metaVersion = $null
$mv = $dumpOutput | Select-String -Pattern "Metadata Version:\s*(\d+)"
if ($mv) { $metaVersion = $mv.Matches[0].Groups[1].Value }

# --- Verify required artifacts ------------------------------------------------
$required = @("dump.cs", "script.json", "stringliteral.json", "il2cpp.h")
foreach ($r in $required) {
    $p = Join-Path $OutputDir $r
    if (-not (Test-Path $p)) { throw "Expected artifact missing: $p" }
}

# --- Write the build record ---------------------------------------------------
$record = [ordered]@{
    generator        = "tooling/regenerate.ps1 (Il2CppDumper v6.7.46)"
    steam_appid      = $AppId
    steam_buildid    = $SteamBuildId
    metadata_version = $metaVersion
    game_dir         = $GameDir
    inputs           = @(
        [ordered]@{ path = $GameAssembly; bytes = (Get-Item $GameAssembly).Length },
        [ordered]@{ path = $Metadata;     bytes = (Get-Item $Metadata).Length }
    )
    generated_at_utc   = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    generated_at_local = (Get-Date).ToString("yyyy-MM-ddTHH:mm:sszzz")
    artifacts          = @(
        foreach ($r in ($required + @("DummyDll"))) {
            $p = Join-Path $OutputDir $r
            if (Test-Path $p) {
                $item = Get-Item $p
                if ($item.PSIsContainer) {
                    [ordered]@{ name = $r; kind = "directory"; entries = (Get-ChildItem $p -Recurse -File).Count }
                } else {
                    [ordered]@{ name = $r; kind = "file"; bytes = $item.Length }
                }
            }
        }
    )
}
$recordPath = Join-Path $OutputDir "build-record.json"
$record | ConvertTo-Json -Depth 5 | Set-Content -Path $recordPath -Encoding UTF8
Write-Host "Build record written: $recordPath"

Write-Host ""
Write-Host "=== Regeneration complete ==="
Write-Host "  steam build id : $SteamBuildId"
Write-Host "  metadata version: $metaVersion"
Write-Host "  artifacts in   : $OutputDir"
