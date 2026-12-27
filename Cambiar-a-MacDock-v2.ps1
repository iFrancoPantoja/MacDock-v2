# Cambia limpiamente a MacDock v2 (C++20 + Direct2D + DirectComposition GPU Liquid Glass)
$ErrorActionPreference = "SilentlyContinue"
Get-Process MacDock, MacDockIsland -ErrorAction SilentlyContinue | Stop-Process -Force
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

$islandCandidates = @(
    (Join-Path $PSScriptRoot "dist\tools\DynamicIsland\MacDockIsland.exe"),
    (Join-Path $PSScriptRoot "dist\MacDockIsland.exe"),
    (Join-Path $PSScriptRoot "build\Release\MacDockIsland.exe"),
    (Join-Path $PSScriptRoot "build\MacDockIsland.exe")
) | Where-Object { Test-Path $_ }
$srcIsland = $islandCandidates | Sort-Object { (Get-Item $_).LastWriteTimeUtc } -Descending | Select-Object -First 1
if ($srcIsland) {
    Copy-Item $srcIsland (Join-Path $dstDir "MacDockIsland.exe") -Force
    Write-Host "MacDockIsland.exe copiado: $srcIsland" -ForegroundColor DarkCyan
}

$srcChangelog = Join-Path $PSScriptRoot "CHANGELOG.md"
if (Test-Path $srcChangelog) {
    Copy-Item $srcChangelog (Join-Path $dstDir "CHANGELOG.md") -Force
}

# Lanzar desacoplado de la consola/Job Object actual (tarea programada -> WMI -> explorer.exe)
$launched = $false
$task = Get-ScheduledTask -TaskName "MacDockAutoStart" -ErrorAction SilentlyContinue
if ($task -and ($task.Actions | Where-Object { $_.Execute -ieq $dstExe })) {
    try {
        Start-ScheduledTask -TaskName "MacDockAutoStart" -ErrorAction Stop
        $launched = $true
    } catch {
        $launched = $false
    }
}
if (-not $launched) {
    try {
        $cimRes = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = "`"$dstExe`"" } -ErrorAction Stop
        if ($cimRes -and $cimRes.ReturnValue -eq 0) {
            $launched = $true
        }
    } catch {
        $launched = $false
    }
}
if (-not $launched) {
    Start-Process explorer.exe -ArgumentList "`"$dstExe`""
}
Write-Host "MacDock v2 actualizado e iniciado desde: $srcExe -> $dstExe" -ForegroundColor Cyan
