<#
.SYNOPSIS
  Configures, builds and tests CustomTrainer with the MSVC x64 toolchain.
.EXAMPLE
  .\scripts\build.ps1                  # Release build + tests
  .\scripts\build.ps1 -Config Debug
  .\scripts\build.ps1 -NoAsi           # core + tests only
#>
param(
    [ValidateSet('Debug', 'Release')][string]$Config = 'Release',
    [switch]$NoAsi,
    [switch]$NoTests,
    [switch]$Clean,
    [ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version   # standaard: VERSION-bestand + .0
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot/.."

function Find-CMake {
    $c = Get-Command cmake -ErrorAction SilentlyContinue
    if ($c) { return $c.Source }
    $cands = @(
        "$env:ProgramFiles\CMake\bin\cmake.exe",
        (Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Kitware.CMake*" -Recurse -Filter cmake.exe -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName)
    ) | Where-Object { $_ -and (Test-Path $_) }
    if ($cands) { return $cands[0] }
    throw "CMake not found. Install with: winget install Kitware.CMake"
}

function Import-VsDevEnv {
    if (Get-Command cl -ErrorAction SilentlyContinue) { return }
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { throw "Visual Studio / Build Tools not found. Install the 'Desktop development with C++' workload." }
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw "MSVC x64 tools not found in any Visual Studio installation." }
    $vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
    $env:PATH = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer;$env:PATH" # vcvars calls vswhere
    cmd /c "`"$vcvars`" >nul 2>&1 && set" | ForEach-Object {
        if ($_ -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process') }
    }
    # Ninja ships with the VS CMake component
    $ninja = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja'
    if (Test-Path $ninja) { $env:PATH = "$ninja;$env:PATH" }
}

Import-VsDevEnv
$cmake = Find-CMake
$cmakeDir = Split-Path $cmake
$env:PATH = "$cmakeDir;$env:PATH"

Push-Location $root
try {
    if (-not (Test-Path 'third_party/imgui/imgui.h')) { git submodule update --init --recursive }
    if ($Clean -and (Test-Path 'build/windows-x64')) { Remove-Item -Recurse -Force 'build/windows-x64' }
    $extra = @("-DTRAINER_BUILD_ASI=$(if ($NoAsi) { 'OFF' } else { 'ON' })")
    if ($Version) { $extra += "-DTRAINER_VERSION_OVERRIDE=$Version" } else { $extra += '-UTRAINER_VERSION_OVERRIDE' }
    & $cmake --preset windows-x64 @extra
    if ($LASTEXITCODE) { throw "CMake configure failed" }
    & $cmake --build --preset "windows-$($Config.ToLower())"
    if ($LASTEXITCODE) { throw "Build failed" }
    if (-not $NoTests) {
        & (Join-Path $cmakeDir 'ctest.exe') --preset "windows-$($Config.ToLower())" --output-on-failure
        if ($LASTEXITCODE) { throw "Tests failed" }
    }
    $asi = "build/windows-x64/$Config/CustomTrainer.asi"
    if (Test-Path $asi) { Write-Host "Built: $(Resolve-Path $asi)" -ForegroundColor Green }
} finally {
    Pop-Location
}
