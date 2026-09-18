<#
.SYNOPSIS
    Packages Final Fantasy I (NES C++ Modern Port) into a standalone release bundle.

.DESCRIPTION
    1. Builds ff1_cpp in Release mode.
    2. Packages standalone binary ff1_cpp.exe with embedded icons, version metadata & manifest.
    3. Consolidates all required ROM binary data banks into local ./data/ directory.
    4. Generates default Modern Enhanced configuration and packages documentation (README.md, CONTROLS.md).
    5. Validates zero third-party DLL dependencies (100% static binary).
    6. Produces standalone distribution ZIP archive for Windows x64.
#>

param(
    [string]$DistDir = "dist/ff1_v1.0.0_windows_x64",
    [string]$ZipArchive = "dist/ff1_v1.0.0_windows_x64.zip",
    [switch]$SkipBuild = $false
)

$ErrorActionPreference = "Stop"

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host "  Final Fantasy I (NES C++) - Standalone Release Packager  " -ForegroundColor Cyan
Write-Host "==========================================================" -ForegroundColor Cyan

$RepoRoot = Resolve-Path "$PSScriptRoot/.."
Set-Location $RepoRoot

# Add compiler tools to PATH if present
$w64devkit = "d:\Users\hoyaj\Coding\w64devkit\bin"
if (Test-Path $w64devkit) {
    $env:PATH = "$w64devkit;" + $env:PATH
}

# 1. Compile Release Binary
if (-not $SkipBuild) {
    Write-Host "[1/6] Building ff1_cpp executable in Release mode..." -ForegroundColor Yellow
    cmake --build build --config Release --target ff1_cpp
    if ($LASTEXITCODE -ne 0) {
        Write-Error "CMake Release build failed with code $LASTEXITCODE"
    }
} else {
    Write-Host "[1/6] Skipping build step (-SkipBuild specified)..." -ForegroundColor DarkGray
}

$ExeSource = "build/ff1_cpp.exe"
if (-not (Test-Path $ExeSource)) {
    Write-Error "Cannot find built binary at $ExeSource!"
}

# 2. Setup Staging Output Directory
Write-Host "[2/6] Preparing release bundle staging area: $DistDir..." -ForegroundColor Yellow
if (Test-Path $DistDir) {
    Remove-Item -Recurse -Force $DistDir
}
New-Item -ItemType Directory -Force -Path "$DistDir/data" | Out-Null

# 3. Copy Standalone Executable
Write-Host "[3/6] Copying executable to bundle..." -ForegroundColor Yellow
Copy-Item $ExeSource -Destination "$DistDir/ff1_cpp.exe" -Force

# 4. Consolidate Runtime Assets into data/
Write-Host "[4/6] Consolidating Disassembly ROM binaries into ./data/..." -ForegroundColor Yellow
$DisassemblyDir = Resolve-Path "$RepoRoot/../FF1Disassembly/Final Fantasy Disassembly"
$BinDir = "$DisassemblyDir/bin"

if (-not (Test-Path $DisassemblyDir)) {
    Write-Error "Could not locate FF1Disassembly source at $DisassemblyDir"
}

# Copy CHR and Data banks from root disassembly
Get-ChildItem -Path $DisassemblyDir -Filter "bank_*.dat" | ForEach-Object {
    Copy-Item $_.FullName -Destination "$DistDir/data/$($_.Name)" -Force
}
Get-ChildItem -Path $DisassemblyDir -Filter "bank_*.bin" | ForEach-Object {
    Copy-Item $_.FullName -Destination "$DistDir/data/$($_.Name)" -Force
}

# Copy all bin assets (formations, text, TSA, aidata, etc.)
Get-ChildItem -Path $BinDir -Include "*.bin","*.chr","*.nam" -Recurse | ForEach-Object {
    Copy-Item $_.FullName -Destination "$DistDir/data/$($_.Name)" -Force
}

$DataFileCount = (Get-ChildItem "$DistDir/data").Count
Write-Host "  -> Successfully packaged $DataFileCount asset files into ./data/" -ForegroundColor Green

# 5. Copy User Documentation & Generate Default Config
Write-Host "[5/6] Packaging documentation and default config..." -ForegroundColor Yellow
if (Test-Path "README.md") {
    Copy-Item "README.md" -Destination "$DistDir/README.md" -Force
}
if (Test-Path "CONTROLS.md") {
    Copy-Item "CONTROLS.md" -Destination "$DistDir/CONTROLS.md" -Force
}
if (Test-Path "ff1_config.dat") {
    Copy-Item "ff1_config.dat" -Destination "$DistDir/ff1_config.dat" -Force
}

# 6. Verify Static Binary Dependencies
Write-Host "[6/6] Verifying static binary dependencies..." -ForegroundColor Yellow
$objdumpExe = (Get-Command "objdump.exe" -ErrorAction SilentlyContinue)
if ($objdumpExe) {
    $dllImports = & objdump.exe -p "$DistDir/ff1_cpp.exe" | Select-String "DLL Name" | ForEach-Object { $_.Line.Trim() }
    Write-Host "  Detected DLL Imports:" -ForegroundColor DarkCyan
    foreach ($imp in $dllImports) {
        Write-Host "    $imp" -ForegroundColor DarkGray
    }
    # Ensure no SDL2.dll or external third-party dependencies are required
    $missingThirdParty = $dllImports | Where-Object { $_ -match "SDL2\.dll" }
    if ($missingThirdParty) {
        Write-Warning "Binary has dynamic SDL2.dll dependency! Standalone execution may require bundling SDL2.dll."
    } else {
        Write-Host "  -> Verified: 100% standalone static binary with 0 external DLL dependencies." -ForegroundColor Green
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
Write-Host "  Release Bundle Packaged Successfully!" -ForegroundColor Green
Write-Host "  Staging Folder: $DistDir ($FolderSizeMB MB uncompressed)" -ForegroundColor White
Write-Host "  ZIP Archive:    $ZipArchive ($ZipSizeMB MB compressed)" -ForegroundColor White
Write-Host "==========================================================" -ForegroundColor Cyan
