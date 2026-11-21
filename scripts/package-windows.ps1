# Builds a release Argus.exe, copies Qt and the MSVC runtime next to it
# and packs everything into dist/Argus-<version>-Windows-x64.zip.
# Usage: $env:QT_DIR = "C:\Qt\6.10.2\msvc2022_64"; scripts/package-windows.ps1
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

$qt = $env:QT_DIR
if (-not $qt) { throw "Set QT_DIR to the Qt installation, e.g. C:\Qt\6.10.2\msvc2022_64" }
$version = (Select-String -Path code/CMakeLists.txt -Pattern 'project\(Argus VERSION ([0-9.]+)').Matches[0].Groups[1].Value
$build = "build/package"
$stage = "build/Argus"
$zip = "dist/Argus-$version-Windows-x64.zip"

cmake -S code -B $build -DCMAKE_PREFIX_PATH="$qt" -DARGUS_BUILD_TESTS=OFF
if ($LASTEXITCODE) { throw "configure failed" }
cmake --build $build --config Release --target argus --parallel
if ($LASTEXITCODE) { throw "build failed" }

Remove-Item -Recurse -Force $stage, $zip -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $stage, dist | Out-Null
Copy-Item "$build/app/Release/Argus.exe" $stage
& "$qt/bin/windeployqt.exe" --release --no-translations --no-opengl-sw "$stage/Argus.exe"
if ($LASTEXITCODE) { throw "windeployqt failed" }
# app-local MSVC runtime, so the user does not need to install the redistributable
foreach ($dll in "msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll") {
    Copy-Item (Join-Path $env:SystemRoot "System32/$dll") $stage
}

Compress-Archive -Path $stage -DestinationPath $zip
Write-Output "Created $zip"
