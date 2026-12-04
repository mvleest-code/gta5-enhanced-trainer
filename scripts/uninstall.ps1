<#
.SYNOPSIS
  Removes CustomTrainer files listed in CustomTrainer/install-manifest.json.
  Keeps config, profiles and logs unless -RemoveUserData is given.
  Never removes Script Hook V, ASI loaders or other mods. Supports -WhatIf.
#>
[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [Parameter(Mandatory = $true)][string]$GamePath,
    [switch]$RemoveUserData
)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name 'GTA5_Enhanced', 'GTA5_Enhanced_BE', 'PlayGTAV' -ErrorAction SilentlyContinue) {
    throw "GTA V is running. Close the game first."
}
$dataDir = Join-Path $GamePath 'CustomTrainer'
$manifestPath = Join-Path $dataDir 'install-manifest.json'
if (-not (Test-Path $manifestPath)) { throw "No install manifest at $manifestPath - nothing removed." }
$manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json

$gameFull = (Resolve-Path $GamePath).Path
foreach ($f in $manifest.files) {
    $p = $f.path
    # Only files inside the game folder that are ours by name.
    if (-not $p.StartsWith($gameFull, [StringComparison]::OrdinalIgnoreCase) -or (Split-Path $p -Leaf) -notmatch '^CustomTrainer\.(asi|pdb)$') {
        Write-Warning "skip unexpected manifest entry $p"; continue
    }
    if (Test-Path $p) {
        if ($f.sha256 -and (Get-FileHash $p).Hash -ne $f.sha256) { Write-Warning "$p was modified after install; removing anyway" }
        if ($PSCmdlet.ShouldProcess($p, 'Remove')) { Remove-Item $p -Force }
    }
}
if ($RemoveUserData) {
    if ($PSCmdlet.ShouldProcess($dataDir, 'Remove user data (config, profiles, logs)')) { Remove-Item $dataDir -Recurse -Force }
} else {
    if ($PSCmdlet.ShouldProcess($manifestPath, 'Remove manifest')) { Remove-Item $manifestPath -Force }
    Write-Host "Kept user data in $dataDir (use -RemoveUserData to delete)."
}
Write-Host "Script Hook V and ASI loaders were not touched. For GTA Online: remove all mods and re-enable BattlEye." -ForegroundColor Yellow
