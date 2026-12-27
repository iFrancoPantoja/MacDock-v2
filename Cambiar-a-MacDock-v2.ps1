# Cambia limpiamente a MacDock v2 (C++20 + Direct2D + DirectComposition GPU Liquid Glass)
$ErrorActionPreference = "SilentlyContinue"
Get-Process MacDock | Stop-Process -Force
Start-Sleep -Milliseconds 600

$dstDir = Join-Path $env:LOCALAPPDATA "MacDockV2"
$dstExe = Join-Path $dstDir "MacDock.exe"
$candidates = @(
    (Join-Path $PSScriptRoot "dist\MacDock.exe"),
    (Join-Path $PSScriptRoot "build\Release\MacDock.exe"),
    (Join-Path $PSScriptRoot "build\MacDock.exe")
) | Where-Object { Test-Path $_ }

$srcExe = $candidates | Sort-Object { (Get-Item $_).LastWriteTimeUtc } -Descending | Select-Object -First 1
if (-not $srcExe) {
    Write-Host "No se encontro MacDock.exe compilado. Ejecuta primero: .\build.ps1 -SkipTests" -ForegroundColor Red
    exit 1
}

New-Item -ItemType Directory -Force $dstDir | Out-Null
Copy-Item $srcExe $dstExe -Force

$srcChangelog = Join-Path $PSScriptRoot "CHANGELOG.md"
if (Test-Path $srcChangelog) {
    Copy-Item $srcChangelog (Join-Path $dstDir "CHANGELOG.md") -Force
}

# Lanzar desacoplado via explorer.exe para que Windows no lo cierre al terminar la consola
Start-Process explorer.exe -ArgumentList "`"$dstExe`""
Write-Host "MacDock v2 actualizado e iniciado desde: $srcExe -> $dstExe" -ForegroundColor Cyan
