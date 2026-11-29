param(
    [ValidateSet('ps', 'xbox', 'keyboard')][string]$Style = 'xbox',
    [string]$Databigs = 'E:\Jogos\UFC 3 v1.14\CUSA06534\databigs',
    [string]$Output = (Join-Path $PSScriptRoot 'dist'),
    [string]$Bindings = (Join-Path $env:LOCALAPPDATA 'UFC3Native\bbport.ini')
)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name 'sacredfire-game' -ErrorAction SilentlyContinue) {
    throw 'Close UFC 3 (sacredfire-game.exe) before patching databigs.'
}
$script = Join-Path $PSScriptRoot 'src\ufc3_button_prompts.py'
& python $script prepare --databigs $Databigs --output $Output --bindings $Bindings
if ($LASTEXITCODE) { throw 'UFC 3 button prompt preparation failed' }
& python $script set --databigs $Databigs --output $Output --style $Style
if ($LASTEXITCODE) { throw "UFC 3 button prompt apply ($Style) failed" }
Write-Host "UFC 3 button prompts set to: $Style"
