<#
.SYNOPSIS
  Bouwt een release: CustomTrainer.asi (Release + tests), de Setup.exe en een losse zip.
  Script Hook V wordt nooit meegeleverd.
.EXAMPLE
  .\scripts\package.ps1                  # versie uit VERSION (+ .0)
  .\scripts\package.ps1 -Version 0.1.4   # zoals de CI doet
#>
[CmdletBinding()]
param(
    [string]$Version,
    [string]$Iscc,
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'
$root  = Resolve-Path "$PSScriptRoot/.."
$stage = Join-Path $root 'build/package'
$dist  = Join-Path $root 'dist'

if (-not $Version) {
    $Version = (Get-Content (Join-Path $root 'VERSION') -Raw).Trim()
    if ($Version -match '^\d+\.\d+$') { $Version += '.0' }
}
if ($Version -notmatch '^\d+\.\d+\.\d+$') { throw "Ongeldige versie '$Version' (verwacht MAJOR.MINOR.PATCH)." }

if (-not $Iscc) {
    $Iscc = @(
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
    ) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
    if (-not $Iscc) { throw 'ISCC.exe (Inno Setup 6) niet gevonden. Installeer met: winget install JRSoftware.InnoSetup' }
}

if (-not $SkipBuild) {
    & "$PSScriptRoot/build.ps1" -Config Release -Version $Version
}
$asi = Join-Path $root 'build/windows-x64/Release/CustomTrainer.asi'
if (-not (Test-Path $asi)) { throw "CustomTrainer.asi niet gevonden: $asi" }

foreach ($dir in @($stage, $dist)) { if (Test-Path $dir) { Remove-Item $dir -Recurse -Force } }
New-Item -ItemType Directory -Force -Path "$stage/config", "$stage/docs/licenses", $dist | Out-Null

Copy-Item $asi $stage
Copy-Item (Join-Path $root 'config/defaults.json'), (Join-Path $root 'config/hud.default.json') "$stage/config"
Copy-Item (Join-Path $root 'README.md'), (Join-Path $root 'LICENSE'), (Join-Path $root 'THIRD_PARTY_NOTICES.md'),
          (Join-Path $root 'docs/IMPLEMENTATION_STATUS.md'), (Join-Path $root 'docs/COMPATIBILITY.md') "$stage/docs"
# Licenties van meegelinkte bibliotheken (verplicht bij MIT/BSD)
Copy-Item (Join-Path $root 'third_party/imgui/LICENSE.txt')   "$stage/docs/licenses/imgui-LICENSE.txt"
Copy-Item (Join-Path $root 'third_party/minhook/LICENSE.txt') "$stage/docs/licenses/minhook-LICENSE.txt"
Copy-Item (Join-Path $root 'third_party/json/LICENSE.MIT')    "$stage/docs/licenses/nlohmann-json-LICENSE.txt"

# Nooit Script Hook V-bestanden in een release
$forbidden = Get-ChildItem $stage -Recurse -File | Where-Object { $_.Name -match '^(ScriptHookV|dinput8|xinput1_4)\.(dll|lib)$' }
if ($forbidden) { throw "Script Hook V-bestanden in de release: $($forbidden.Name -join ', ')" }

# Losse zip voor handmatige installatie
$zipRoot = Join-Path $root 'build/zip'
if (Test-Path $zipRoot) { Remove-Item $zipRoot -Recurse -Force }
New-Item -ItemType Directory -Force "$zipRoot/CustomTrainer/docs" | Out-Null
Copy-Item "$stage/CustomTrainer.asi" $zipRoot
Copy-Item "$stage/config/defaults.json" "$zipRoot/CustomTrainer/config.json"
New-Item -ItemType Directory -Force "$zipRoot/CustomTrainer/profiles" | Out-Null
Copy-Item "$stage/config/hud.default.json" "$zipRoot/CustomTrainer/profiles/Default.json"
Copy-Item "$stage/docs/*" "$zipRoot/CustomTrainer/docs" -Recurse
Compress-Archive -Path "$zipRoot/*" -DestinationPath (Join-Path $dist "CustomTrainer-$Version.zip")

& $Iscc /Q "/DAppVersion=$Version" "/DStage=$stage" "/O$dist" (Join-Path $root 'installer/CustomTrainer.iss')
if ($LASTEXITCODE -ne 0) { throw "ISCC faalde met code $LASTEXITCODE." }

$sums = Get-ChildItem $dist -File | Where-Object Name -ne 'SHA256SUMS.txt' | Sort-Object Name | ForEach-Object {
    '{0}  {1}' -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(), $_.Name
}
[IO.File]::WriteAllLines((Join-Path $dist 'SHA256SUMS.txt'), [string[]]$sums)
Get-ChildItem $dist | Format-Table Name, Length -AutoSize
