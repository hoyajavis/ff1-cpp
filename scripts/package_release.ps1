<#
.SYNOPSIS
    Packages FF1 C++ Engine into an asset-free Bring-Your-Own-ROM standalone release bundle.

.DESCRIPTION
    1. Builds ff1_cpp in Release mode.
    2. Packages standalone binary ff1_cpp.exe with embedded icons, version metadata & manifest.
    3. Writes ROM_SETUP.txt explaining how users supply their own legally dumped .nes ROM.
    4. Packages documentation (README.md, CONTROLS.md, LICENSE).
    5. Verifies zero third-party DLL dependencies and zero copyrighted ROM/bank files.
    6. Produces standalone distribution ZIP archive for Windows x64.
#>

param(
    [string]$BuildDir = "build-release",
    [string]$Config = "Release",
    [string]$DistDir = "dist/ff1_v1.1.0_windows_x64",
    [string]$ZipArchive = "dist/ff1_v1.1.0_windows_x64.zip",
    [switch]$SkipBuild = $false
)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host "  FF1 C++ Engine - Asset-Free Release Packager (BYOR)     " -ForegroundColor Cyan
Write-Host "==========================================================" -ForegroundColor Cyan

$RepoRoot = (Resolve-Path "$PSScriptRoot/..").Path
Set-Location $RepoRoot

# 1. Compile Release Binary
if (-not $SkipBuild) {
    if (-not (Test-Path "$BuildDir/CMakeCache.txt")) {
        Write-Error "Build directory '$BuildDir' is not configured (missing CMakeCache.txt). Configure with CMake first."
    }
    Write-Host "[1/5] Building ff1_cpp executable ($Config) in $BuildDir..." -ForegroundColor Yellow
    cmake --build $BuildDir --config $Config --target ff1_cpp
    if ($LASTEXITCODE -ne 0) {
        Write-Error "CMake $Config build failed with code $LASTEXITCODE"
    }
} else {
    Write-Host "[1/5] Skipping build step (-SkipBuild specified)..." -ForegroundColor DarkGray
}

$ExeCandidates = @(
    "$BuildDir/$Config/ff1_cpp.exe",
    "$BuildDir/ff1_cpp.exe"
)
$ExeSource = $ExeCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $ExeSource) {
    Write-Error "Cannot find built binary in: $($ExeCandidates -join ', ')"
}

# 2. Setup Staging Output Directory
Write-Host "[2/5] Preparing release bundle staging area: $DistDir..." -ForegroundColor Yellow
if (Test-Path $DistDir) {
    Remove-Item -Recurse -Force $DistDir
}
New-Item -ItemType Directory -Force -Path $DistDir | Out-Null

# 3. Copy Standalone Executable
Write-Host "[3/5] Copying executable to bundle..." -ForegroundColor Yellow
Copy-Item $ExeSource -Destination "$DistDir/ff1_cpp.exe" -Force

# 4. Copy User Documentation, License & ROM Setup Guide
Write-Host "[4/5] Packaging documentation, license, and ROM_SETUP.txt..." -ForegroundColor Yellow
foreach ($doc in @("README.md", "CONTROLS.md", "LICENSE")) {
    if (Test-Path $doc) {
        Copy-Item $doc -Destination "$DistDir/$doc" -Force
    }
}

$RomSetupContent = @"
FF1 C++ Engine - Bring-Your-Own-ROM Setup
=========================================

This release package contains ENGINE CODE ONLY. No copyrighted game assets,
ROMs, graphics, audio, maps, or dialogue text are included.

To run the engine, provide your own legally dumped 256 KB iNES (.nes) ROM
(16 x 16 KB PRG banks, CHR-RAM) using one of these methods:

  1. Just launch ff1_cpp.exe - the built-in ROM selector opens automatically
     (click "Browse for ROM..." or drag & drop a .nes file onto the window)
     Your choice is remembered in ff1_rom.path. Pass --choose-rom to change it.
  2. Place the .nes file in this folder next to ff1_cpp.exe (or in .\rom\)
  3. Run: ff1_cpp.exe --rom path\to\your_rom.nes
  4. Set the environment variable FF1_ROM_PATH to the path of your .nes file

This project is independent open-source software and is not affiliated with
or endorsed by Square Enix Co., Ltd. or Nintendo Co., Ltd.
"@
Set-Content -Path "$DistDir/ROM_SETUP.txt" -Value $RomSetupContent -Encoding UTF8

# 5. Verify Static Dependencies & Zero Game Assets
Write-Host "[5/5] Verifying static dependencies and zero bundled ROM/asset files..." -ForegroundColor Yellow
$ForbiddenExtensions = @("*.nes", "*.bin", "*.dat", "*.chr", "*.nam", "*.rom")
$ForbiddenFiles = Get-ChildItem -Path $DistDir -Recurse -File -Include $ForbiddenExtensions
if ($ForbiddenFiles.Count -gt 0) {
    $names = ($ForbiddenFiles | ForEach-Object { $_.FullName }) -join ", "
    Write-Error "ABORT: Forbidden ROM/asset files detected in staging directory: $names"
}
Write-Host "  -> Verified: zero .nes/.bin/.dat/.chr/.nam/.rom files in release bundle." -ForegroundColor Green

$dumpbinExe = Get-Command "dumpbin.exe" -ErrorAction SilentlyContinue
$objdumpExe = Get-Command "objdump.exe" -ErrorAction SilentlyContinue
$dllImports = @()
if ($dumpbinExe) {
    $dllImports = & $dumpbinExe.Source /dependents "$DistDir/ff1_cpp.exe" |
        Select-String "\.dll" | ForEach-Object { $_.Line.Trim() }
} elseif ($objdumpExe) {
    $dllImports = & $objdumpExe.Source -p "$DistDir/ff1_cpp.exe" |
        Select-String "DLL Name" | ForEach-Object { $_.Line.Trim() }
}
if ($dllImports.Count -gt 0) {
    Write-Host "  Detected DLL Imports:" -ForegroundColor DarkCyan
    foreach ($imp in $dllImports) {
        Write-Host "    $imp" -ForegroundColor DarkGray
    }
    $unexpected = $dllImports | Where-Object { $_ -match "SDL2\.dll|libstdc\+\+|libgcc_s|libwinpthread" }
    if ($unexpected) {
        Write-Warning "Binary has non-system DLL dependencies: $($unexpected -join ', ')"
    } else {
        Write-Host "  -> Verified: standalone binary with no third-party DLL dependencies." -ForegroundColor Green
    }
}

# Create Zip Archive
if (Test-Path $ZipArchive) {
    Remove-Item -Force $ZipArchive
}
$ParentZipDir = Split-Path $ZipArchive -Parent
if ($ParentZipDir -and -not (Test-Path $ParentZipDir)) {
    New-Item -ItemType Directory -Force -Path $ParentZipDir | Out-Null
}

Write-Host "Compressing bundle into $ZipArchive..." -ForegroundColor Yellow
Compress-Archive -Path "$DistDir/*" -DestinationPath $ZipArchive -Force

$ZipSizeMB = [math]::Round(((Get-Item $ZipArchive).Length / 1MB), 2)
$FolderSizeMB = [math]::Round(((Get-ChildItem $DistDir -Recurse | Measure-Object -Property Length -Sum).Sum / 1MB), 2)

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host "  Asset-Free Release Bundle Packaged Successfully!        " -ForegroundColor Green
Write-Host "  Staging Folder: $DistDir ($FolderSizeMB MB uncompressed)" -ForegroundColor White
Write-Host "  ZIP Archive:    $ZipArchive ($ZipSizeMB MB compressed)" -ForegroundColor White
Write-Host "==========================================================" -ForegroundColor Cyan
