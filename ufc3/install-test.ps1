param(
    [ValidateSet('Install', 'Remove')][string]$Action = 'Install',
    [string]$Game = 'E:\Jogos\PORTHEON\games\UFC3\bin',
    [string]$Databigs = 'E:\Jogos\UFC 3 v1.14\CUSA06534\databigs'
)
$ErrorActionPreference = 'Stop'
$files = @('winmm.dll', 'ufc3_actions_core.dll', 'ufc3_actions_layer.dll', 'ufc3_actions_layer.json', 'ufc3_actions_restart.exe', 'ufc3_keycap_sync.exe')
if (!(Test-Path -LiteralPath (Join-Path $Game 'sacredfire-game.exe'))) { throw 'UFC 3 native executable not found' }
if (Get-Process -Name 'sacredfire-game' -ErrorAction SilentlyContinue) { throw 'Close UFC 3 before changing overlay files' }
$backup = Join-Path $Game 'ufc3-overlay-backup'
$marker = Join-Path $backup 'installed.marker'
if ($Action -eq 'Install') {
    New-Item -ItemType Directory -Path $backup -Force | Out-Null
    foreach ($file in $files) {
        $target = Join-Path $Game $file
        $saved = Join-Path $backup $file
        if (!(Test-Path -LiteralPath $marker) -and (Test-Path -LiteralPath $target) -and !(Test-Path -LiteralPath $saved)) {
            Copy-Item -LiteralPath $target -Destination $saved
        }
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot "dist\$file") -Destination $target -Force
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'dist\ufc3_buttonart_*') -Destination $Game -Force -ErrorAction SilentlyContinue
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'dist\ufc3_direct_icons_*') -Destination $Game -Force -ErrorAction SilentlyContinue
    Set-Content -LiteralPath (Join-Path $Game 'ufc3_buttonart_databigs.txt') -Value $Databigs -Encoding UTF8
    Set-Content -LiteralPath $marker -Value 'UFC 3 Actions Overlay installed' -Encoding Ascii
    Write-Host 'UFC 3 overlay installed.'
} else {
    foreach ($file in $files) {
        $target = Join-Path $Game $file
        $saved = Join-Path $backup $file
        if (Test-Path -LiteralPath $saved) { Copy-Item -LiteralPath $saved -Destination $target -Force }
        elseif (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Force }
    }
    if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
    Write-Host 'UFC 3 overlay removed; prior files restored.'
}
