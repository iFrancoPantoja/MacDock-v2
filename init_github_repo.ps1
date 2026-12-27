# Script interactivo para conectar MacDock-v2 a tu repositorio personal de GitHub
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $repoRoot

Write-Host "=== Configuracion de repositorio personal GitHub para MacDock-v2 ===" -ForegroundColor Cyan

$owner = Read-Host "Ingresa tu usuario de GitHub (ej. miusuario)"
$repoName = Read-Host "Ingresa el nombre del repositorio [MacDock-v2]"
if ([string]::IsNullOrWhiteSpace($repoName)) {
    $repoName = "MacDock-v2"
}
if ([string]::IsNullOrWhiteSpace($owner)) {
    Write-Error "El usuario de GitHub no puede estar vacio."
    exit 1
}

$gitignorePath = Join-Path $repoRoot ".gitignore"
if (-not (Test-Path $gitignorePath)) {
    @"
build/
out/
.vs/
CMakeCache.txt
CMakeFiles/
*.obj
*.pdb
*.ilk
*.user
*.log
*.dmp
"@ | Set-Content -Path $gitignorePath -Encoding UTF8
    Write-Host "Se creo .gitignore" -ForegroundColor Green
}

if (-not (Test-Path (Join-Path $repoRoot ".git"))) {
    git init
    git branch -M main
}

$remoteUrl = "https://github.com/$owner/$repoName.git"
$existingRemote = git remote 2>$null
if ($existingRemote -contains "origin") {
    git remote set-url origin $remoteUrl
} else {
    git remote add origin $remoteUrl
}

git add .
$status = git status --porcelain
if (-not [string]::IsNullOrWhiteSpace($status)) {
    git commit -m "Edicion personal MacDock v2 en espanol"
} else {
    Write-Host "No hay cambios nuevos para commitear." -ForegroundColor Yellow
}

Write-Host ""
Write-Host "Recuerda actualizar src\app\PersonalRepoConfig.h con:" -ForegroundColor Yellow
Write-Host "  kGithubOwner = L`"$owner`";"
Write-Host "  kGithubRepo  = L`"$repoName`";"
Write-Host ""

$pushNow = Read-Host "Subir ahora a ${remoteUrl}? (s/N)"
if ($pushNow -match '^[sSyY]') {
    git push -u origin main
    Write-Host "Repositorio conectado y subido correctamente." -ForegroundColor Green
} else {
    Write-Host "Listo localmente. Cuando quieras subir ejecuta: git push -u origin main" -ForegroundColor Cyan
}
