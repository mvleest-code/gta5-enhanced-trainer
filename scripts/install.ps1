<#
.SYNOPSIS
  Installs CustomTrainer.asi into GTA V Enhanced (Story Mode only).
.DESCRIPTION
  - Detects the Steam install (or use -GamePath), refuses while GTA is running.
  - Reports the game build and checks for the official Script Hook V runtime
    and its ASI loader. It never downloads, installs or replaces Script Hook V,
    loaders or any game file.
  - Verifies that ScriptHookV.dll exports the functions CustomTrainer imports.
  - Backs up previous CustomTrainer files, never overwrites user config/profiles.
  - Writes CustomTrainer/install-manifest.json used by uninstall.ps1.
  Supports -WhatIf.
.EXAMPLE
  .\scripts\install.ps1 -WhatIf
  .\scripts\install.ps1 -GamePath "D:\SteamLibrary\steamapps\common\Grand Theft Auto V Enhanced"
#>
[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [string]$GamePath,
    [ValidateSet('Debug', 'Release')][string]$Config = 'Release',
    [switch]$SkipBuild,
    [switch]$Force   # install even if Script Hook V / loader checks fail
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot/.."
$requiredExports = @(
    '?scriptWait@@YAXK@Z', '?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z', '?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z',
    '?nativeInit@@YAX_K@Z', '?nativePush64@@YAX_K@Z', '?nativeCall@@YAPEA_KXZ', '?getGameVersion@@YA?AW4eGameVersion@@XZ')

function Find-GamePath {
    $steam = (Get-ItemProperty HKCU:\Software\Valve\Steam -ErrorAction SilentlyContinue).SteamPath
    $libs = @()
    if ($steam) {
        $libs += $steam
        $vdf = Join-Path $steam 'steamapps/libraryfolders.vdf'
        if (Test-Path $vdf) {
            Select-String -Path $vdf -Pattern '"path"\s+"([^"]+)"' | ForEach-Object { $libs += $_.Matches[0].Groups[1].Value -replace '\\\\', '\' }
        }
    }
    foreach ($l in $libs | Select-Object -Unique) {
        $p = Join-Path $l 'steamapps/common/Grand Theft Auto V Enhanced'
        if (Test-Path (Join-Path $p 'GTA5_Enhanced.exe')) { return (Resolve-Path $p).Path }
    }
    return $null
}

function Get-Exports([string]$dll) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { return $null }
    $vs = & $vswhere -latest -products * -property installationPath
    $dumpbin = Get-ChildItem "$vs\VC\Tools\MSVC" -Recurse -Filter dumpbin.exe -ErrorAction SilentlyContinue |
        Where-Object FullName -match 'Hostx64\\x64' | Select-Object -First 1 -ExpandProperty FullName
    if (-not $dumpbin) { return $null }
    return (& $dumpbin /nologo /exports $dll) -join "`n"
}

if (-not $GamePath) { $GamePath = Find-GamePath }
if (-not $GamePath -or -not (Test-Path (Join-Path $GamePath 'GTA5_Enhanced.exe'))) {
    throw "GTA V Enhanced not found. Pass -GamePath '<folder containing GTA5_Enhanced.exe>'."
}
Write-Host "Game folder : $GamePath"

if (Get-Process -Name 'GTA5_Enhanced', 'GTA5_Enhanced_BE', 'PlayGTAV' -ErrorAction SilentlyContinue) {
    throw "GTA V is running. Close the game first."
}

$exe = Get-Item (Join-Path $GamePath 'GTA5_Enhanced.exe')
Write-Host "Game build  : $($exe.VersionInfo.FileVersion)"

$problems = @()
$shv = Join-Path $GamePath 'ScriptHookV.dll'
if (-not (Test-Path $shv)) {
    $problems += "ScriptHookV.dll not found. Download the official runtime for your build from https://www.dev-c.com/gtav/scripthookv/ and follow its README."
} else {
    Write-Host "ScriptHookV : $((Get-Item $shv).VersionInfo.FileVersion)"
    $exports = Get-Exports $shv
    if ($null -eq $exports) {
        Write-Warning "dumpbin not available - cannot verify ScriptHookV.dll exports."
    } else {
        $missing = $requiredExports | Where-Object { $exports -notmatch [regex]::Escape($_) }
        if ($missing) { $problems += "ScriptHookV.dll lacks exports used by CustomTrainer: $($missing -join ', ')" }
        else { Write-Host "ScriptHookV : all 7 required exports present" }
    }
}
$loaders = @('dinput8.dll', 'xinput1_4.dll', 'version.dll', 'winmm.dll') | Where-Object { Test-Path (Join-Path $GamePath $_) }
if (-not $loaders) { $problems += "No ASI loader found next to GTA5_Enhanced.exe. Install the loader shipped with the official Script Hook V release (see its README)." }
else { Write-Host "ASI loader  : $($loaders -join ', ') (not verified)" }
if (Test-Path (Join-Path $GamePath 'NativeTrainer.asi')) {
    Write-Warning "NativeTrainer.asi is installed; consider disabling it for first tests (hotkey conflicts)."
}
if ($problems) {
    $problems | ForEach-Object { Write-Warning $_ }
    if (-not $Force) { throw "Pre-install checks failed (use -Force to copy files anyway)." }
}

if (-not $SkipBuild) {
    & "$PSScriptRoot/build.ps1" -Config $Config
    if ($LASTEXITCODE) { throw "Build failed" }
}
$asi = Join-Path $root "build/windows-x64/$Config/CustomTrainer.asi"
if (-not (Test-Path $asi)) { throw "CustomTrainer.asi not found at $asi - build first." }

$dataDir = Join-Path $GamePath 'CustomTrainer'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$installed = @()

function Copy-Owned([string]$src, [string]$dst, [switch]$KeepExisting) {
    if ((Test-Path $dst) -and $KeepExisting) { Write-Host "keep  $dst (user file)"; return }
    if (Test-Path $dst) {
        $backupDir = Join-Path $dataDir "backup-$stamp"
        if ($PSCmdlet.ShouldProcess($dst, "Back up to $backupDir")) {
            New-Item -ItemType Directory -Force $backupDir | Out-Null
            Copy-Item $dst $backupDir -Force
        }
    }
    if ($PSCmdlet.ShouldProcess($dst, "Copy $src")) {
        New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
        Copy-Item $src $dst -Force
    }
    $script:installed += $dst
}

Copy-Owned $asi (Join-Path $GamePath 'CustomTrainer.asi')
$pdb = [IO.Path]::ChangeExtension($asi, '.pdb')
if (Test-Path $pdb) { Copy-Owned $pdb (Join-Path $GamePath 'CustomTrainer.pdb') }
Copy-Owned (Join-Path $root 'config/defaults.json') (Join-Path $dataDir 'config.json') -KeepExisting
Copy-Owned (Join-Path $root 'config/hud.default.json') (Join-Path $dataDir 'profiles/Default.json') -KeepExisting

$manifest = [ordered]@{
    product   = 'CustomTrainer'
    installed = (Get-Date).ToString('o')
    gameBuild = $exe.VersionInfo.FileVersion
    files     = @($installed | Where-Object { $_ -match '\.(asi|pdb)$' } | ForEach-Object {
        [ordered]@{ path = $_; sha256 = if (Test-Path $_) { (Get-FileHash $_).Hash } else { $null } } })
    userFiles = @('CustomTrainer/config.json', 'CustomTrainer/settings-profiles.json', 'CustomTrainer/profiles', 'CustomTrainer/logs')
}
if ($PSCmdlet.ShouldProcess((Join-Path $dataDir 'install-manifest.json'), 'Write manifest')) {
    New-Item -ItemType Directory -Force $dataDir | Out-Null
    $manifest | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $dataDir 'install-manifest.json') -Encoding utf8
}
Write-Host ""
Write-Host "Done. Start GTA V Enhanced via Steam, choose Story Mode (BattlEye off for Story Mode as documented by Rockstar)," -ForegroundColor Green
Write-Host "then check CustomTrainer\logs\trainer.log and press INSERT." -ForegroundColor Green
