# Cambia limpiamente a MacDock v2 (C++20 + Direct2D + DirectComposition GPU Liquid Glass)
$ErrorActionPreference = "SilentlyContinue"
Get-Process MacDock | Stop-Process -Force
Start-Sleep -Milliseconds 600
$dstDir = Join-Path $env:LOCALAPPDATA "MacDockV2"
$dstExe = Join-Path $dstDir "MacDock.exe"
$srcExe = "c:\Users\xfran\Downloads\MacDock-v2\build\MacDock.exe"
if (Test-Path $srcExe) {
    New-Item -ItemType Directory -Force $dstDir | Out-Null
    Copy-Item $srcExe $dstExe -Force
}
# Lanzar desacoplado via explorer.exe para que Windows no lo cierre al terminar la consola
Start-Process explorer.exe -ArgumentList "`"$dstExe`""
Write-Host "MacDock v2 (GPU C++20 Liquid Glass) iniciado: $dstExe" -ForegroundColor Cyan
