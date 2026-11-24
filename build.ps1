# Builds out\Release\FC2MouseFix.dll. -Install copies it into the game's bin\plugins.
param(
    [switch]$Install,
    [string]$GameBin = "G:\SteamLibrary\steamapps\common\Far Cry 2\bin"
)
$ErrorActionPreference = "Stop"
$cmake = "G:\Microsoft\VisualStudio\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

& $cmake -S $PSScriptRoot -B "$PSScriptRoot\out" -A Win32
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $cmake --build "$PSScriptRoot\out" --config Release
if ($LASTEXITCODE) { exit $LASTEXITCODE }

if ($Install) {
    Copy-Item "$PSScriptRoot\out\Release\FC2MouseFix.dll" "$GameBin\plugins\" -Force
    Write-Host "Installed to $GameBin\plugins"
}
