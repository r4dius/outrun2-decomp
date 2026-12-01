param([switch]$InstallDependencies)
# The PS4 build (OpenOrbis): toolchain and libraries, eboot.bin, then the package.
$ErrorActionPreference = 'Stop'
$windowsPath = $PSScriptRoot.Replace('\', '/')
$linuxPath = & wsl.exe -d Ubuntu-26.04 -- wslpath -a $windowsPath
if ($LASTEXITCODE -ne 0) { throw 'Ubuntu-26.04 WSL is required.' }
if ($InstallDependencies) {
    & wsl.exe -d Ubuntu-26.04 -u root -- apt-get update
    if ($LASTEXITCODE -ne 0) { throw 'apt update failed.' }
    & wsl.exe -d Ubuntu-26.04 -u root -- apt-get install -y build-essential clang lld llvm cmake ninja-build curl pkg-config python3
    if ($LASTEXITCODE -ne 0) { throw 'Dependency installation failed.' }
}
& wsl.exe -d Ubuntu-26.04 -- bash "$linuxPath/tools/setup_ps4_sdk.sh"
if ($LASTEXITCODE -ne 0) { throw 'PS4 toolchain installation failed.' }
& wsl.exe -d Ubuntu-26.04 -- bash "$linuxPath/tools/build_ps4.sh"
if ($LASTEXITCODE -ne 0) { throw 'PS4 build failed.' }
if (-not (Get-Command dotnet -ErrorAction SilentlyContinue)) { throw 'A .NET runtime is required for the PS4 package.' }
& "$PSScriptRoot\tools\build_ps4_pkg.ps1"
