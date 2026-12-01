param([string]$Distro = 'Ubuntu-26.04')
# Packs the PS4 title tree of tools/build_ps4.sh (work\ps4\build\pkg, pkg.gp4)
# into work\deliver\ps4\OutRun2006-PS4.pkg with the OpenOrbis PkgTool.Core.
# Its .NET Core 3.0 build runs on any newer installed .NET runtime.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$pkg = Join-Path $root 'work\ps4\build\pkg'
if (-not (Test-Path (Join-Path $pkg 'pkg.gp4'))) { throw "Build the title first (tools/build_ps4.sh): $pkg" }
$toolchain = (& wsl.exe -d $Distro -- bash -lc 'wslpath -w "${OR2_PS4_TOOL_ROOT:-$HOME/.local/share/outrun-ps4}/OpenOrbis/PS4Toolchain"') -join ''
$tool = Join-Path $toolchain.Trim() 'bin\windows\PkgTool.Core.exe'
if (-not (Test-Path $tool)) { throw "Install the toolchain with tools/setup_ps4_sdk.sh: $tool" }
$env:DOTNET_ROLL_FORWARD = 'Major'
Push-Location $pkg
try {
    & $tool pkg_build pkg.gp4 .
    if ($LASTEXITCODE -ne 0) { throw 'PS4 package build failed.' }
} finally { Pop-Location }
$built = Get-ChildItem $pkg -Filter '*.pkg' | Select-Object -First 1
if (-not $built) { throw 'PkgTool.Core wrote no package.' }
$out = Join-Path $root 'work\deliver\ps4'
New-Item -ItemType Directory -Force $out | Out-Null
Move-Item -Force $built.FullName (Join-Path $out 'OutRun2006-PS4.pkg')
Get-FileHash (Join-Path $out 'OutRun2006-PS4.pkg'), (Join-Path $out 'eboot.bin') -Algorithm SHA256 |
    ForEach-Object { '{0}  {1}' -f $_.Hash.ToLower(), (Split-Path -Leaf $_.Path) } |
    Set-Content -Encoding ascii (Join-Path $out 'SHA256SUMS')
Write-Host "PS4 package: $out\OutRun2006-PS4.pkg"
