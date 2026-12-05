<#
  Hulpscript van de installer: controleert en installeert een Script Hook V-zip
  die de speler zelf heeft gedownload van https://www.dev-c.com/gtav/scripthookv/.
  Script Hook V wordt nooit meegeleverd of zelf gedownload.

  -Mode Validate : exit 0 als de zip ScriptHookV.dll bevat, anders 3.
  -Mode Install  : kopieert ScriptHookV.dll en de ASI-loader (xinput1_4.dll/dinput8.dll)
                   naar de gamemap, maakt eerst een back-up van bestaande versies en
                   schrijft de namen van de geplaatste bestanden naar -ListFile.
#>
param(
    [Parameter(Mandatory)][ValidateSet('Validate', 'Install')][string]$Mode,
    [Parameter(Mandatory)][string]$Zip,
    [string]$Game,
    [string]$ListFile
)
$ErrorActionPreference = 'Stop'
$loaders = @('xinput1_4.dll', 'dinput8.dll')

try {
    if ($Mode -eq 'Validate') {
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $archive = [IO.Compression.ZipFile]::OpenRead($Zip)
        try {
            $hasShv = $archive.Entries | Where-Object { $_.Name -ieq 'ScriptHookV.dll' }
        } finally { $archive.Dispose() }
        if ($hasShv) { exit 0 } else { exit 3 }
    }

    $temp = Join-Path ([IO.Path]::GetTempPath()) ('shv-' + [guid]::NewGuid())
    Expand-Archive -LiteralPath $Zip -DestinationPath $temp -Force
    try {
        $shv = Get-ChildItem $temp -Recurse -Filter 'ScriptHookV.dll' | Select-Object -First 1
        if (-not $shv) { exit 3 }
        $files = @($shv) + @(Get-ChildItem $shv.DirectoryName -File | Where-Object { $loaders -contains $_.Name.ToLowerInvariant() })

        $backup = Join-Path $Game ('CustomTrainer\backup\scripthookv-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
        $placed = @()
        foreach ($f in $files) {
            $dest = Join-Path $Game $f.Name
            # Een loader-DLL van een andere maker (bv. Ultimate ASI Loader, ReShade) nooit overschrijven.
            if ((Test-Path $dest) -and ($f.Name -ine 'ScriptHookV.dll') -and
                ((Get-Item $dest).VersionInfo.CompanyName -ne 'Alexander Blade')) {
                Write-Warning "$($f.Name) is van een andere mod en blijft staan."
                continue
            }
            if (Test-Path $dest) {
                New-Item -ItemType Directory -Force $backup | Out-Null
                Copy-Item $dest $backup -Force
            }
            Copy-Item $f.FullName $dest -Force
            $placed += $f.Name
        }
        if ($ListFile) {
            New-Item -ItemType Directory -Force (Split-Path $ListFile) | Out-Null
            Set-Content -Path $ListFile -Value $placed -Encoding ascii
        }
        exit 0
    } finally {
        Remove-Item $temp -Recurse -Force -ErrorAction SilentlyContinue
    }
} catch {
    Write-Error $_
    exit 1
}
