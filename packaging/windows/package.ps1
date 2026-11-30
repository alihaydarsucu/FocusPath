# Packages a Windows build of FocusPath:
#   dist/FocusPath/                                 the app folder
#   dist/FocusPath-<version>-windows-x64.zip        portable, unzip and run
#   dist/FocusPath-<version>-windows-x64-setup.exe  per-user installer (Inno Setup)
# each with a .sha256 file.
#
#   packaging/windows/package.ps1 -BuildDir build
#
# Needs windeployqt (from the Qt used for the build) on PATH, and Inno Setup 6
# (installed with Chocolatey when missing).
param([string]$BuildDir = "build")
$ErrorActionPreference = "Stop"

$root = Resolve-Path "$PSScriptRoot/../.."
$version = (Select-String -Path "$root/CMakeLists.txt" -Pattern 'project\(focuspath VERSION ([0-9.]+)').Matches[0].Groups[1].Value
$dist = Join-Path $root "dist"
$app = Join-Path $dist "FocusPath"

Remove-Item -Recurse -Force $dist -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $app | Out-Null
Copy-Item (Join-Path $BuildDir "FocusPath.exe") $app

# Qt libraries, plugins and Qt's own translations next to the exe.
windeployqt --release --no-system-d3d-compiler --no-opengl-sw --translations en,tr (Join-Path $app "FocusPath.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

# The Visual C++ runtime, app-local, so no separate redistributable is needed.
foreach ($dll in "msvcp140.dll", "msvcp140_1.dll", "vcruntime140.dll", "vcruntime140_1.dll") {
    $src = Join-Path $env:SystemRoot "System32/$dll"
    if (Test-Path $src) { Copy-Item $src $app }
}
Copy-Item "$root/LICENSE" "$app/LICENSE.txt"
Copy-Item "$root/PRIVACY.md" "$app/PRIVACY.md"

function Write-Sha256($file) {
    $hash = (Get-FileHash -Algorithm SHA256 $file).Hash.ToLower()
    "$hash  $(Split-Path $file -Leaf)" | Set-Content -NoNewline -Encoding ascii "$file.sha256"
}

$zip = Join-Path $dist "FocusPath-$version-windows-x64.zip"
Compress-Archive -Path $app -DestinationPath $zip
Write-Sha256 $zip

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc)) {
    choco install innosetup -y --no-progress | Out-Null
}
& $iscc "/DAppVersion=$version" "/DSourceDir=$app" "/DOutputDir=$dist" "$PSScriptRoot/focuspath.iss"
if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed" }
Write-Sha256 (Join-Path $dist "FocusPath-$version-windows-x64-setup.exe")

Get-ChildItem $dist
