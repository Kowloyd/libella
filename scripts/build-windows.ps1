# Build + test + installer on Windows 10/11 (x64).
# Needs: Visual Studio 2022 (Desktop development with C++), CMake, Inno Setup 6 (https://jrsoftware.org/isinfo.php)
#   powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")
$version = (Select-String -Path CMakeLists.txt -Pattern 'project\(LIBELLA VERSION ([0-9.]+)').Matches[0].Groups[1].Value
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLIBELLA_COPY_AFTER_BUILD=OFF
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
$iscc = (Get-Command iscc -ErrorAction SilentlyContinue).Source
if (-not $iscc) { $iscc = "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" }
& $iscc "/DMyAppVersion=$version" "/DBuildDir=$PWD\build" packaging\windows\libella.iss
Write-Host "Installer: build\installer\Libella-$version-Windows-x64-Setup.exe"
