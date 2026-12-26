param(
    [Parameter(Mandatory = $false)]
    [string] $Mensaje = ''
)

$ErrorActionPreference = 'Stop'

Set-Location (Split-Path -Parent $MyInvocation.MyCommand.Path)

$branch = git branch --show-current
if ($LASTEXITCODE -ne 0) {
    throw 'No se pudo consultar Git. Verifica que Git esté instalado.'
}
if ($branch -ne 'main') {
    throw "La rama actual es '$branch'. Este script solo trabaja con la rama main."
}

$status = git status --porcelain
if ($LASTEXITCODE -ne 0) {
    throw 'No se pudo consultar el estado del repositorio.'
}
if ($status -match '^(UU|AA|DD|AU|UA|DU|UD) ') {
    Write-Host 'Hay conflictos sin resolver. No se hará ningún commit ni push.' -ForegroundColor Red
    git status
    exit 1
}
if ($status) {
    if ([string]::IsNullOrWhiteSpace($Mensaje)) {
        $Mensaje = Read-Host 'Escribe el mensaje del commit'
    }
    if ([string]::IsNullOrWhiteSpace($Mensaje)) {
        throw 'El mensaje del commit no puede estar vacío.'
    }

    Write-Host 'Preparando cambios...' -ForegroundColor Cyan
    git add -A
    if ($LASTEXITCODE -ne 0) {
        throw 'No se pudieron preparar los cambios.'
    }
    # Keep both identities consistent across development machines.
    $env:GIT_AUTHOR_NAME = $env:GIT_COMMITTER_NAME = 'Oscar Flor'
    $env:GIT_AUTHOR_EMAIL = $env:GIT_COMMITTER_EMAIL = 'oflor@yahoo.com'
    git commit -m $Mensaje
    if ($LASTEXITCODE -ne 0) {
        throw 'No se pudo crear el commit.'
    }
}

Write-Host 'Actualizando referencias remotas...' -ForegroundColor Cyan
git fetch origin
if ($LASTEXITCODE -ne 0) {
    throw 'No se pudieron descargar las referencias remotas.'
}

git show-ref --verify --quiet refs/remotes/origin/main
if ($LASTEXITCODE -eq 0) {
    $pending = git rev-list --count origin/main..HEAD
    if ($LASTEXITCODE -ne 0) {
        throw 'No se pudo comparar main con origin/main.'
    }
    if ($pending -eq '0') {
        Write-Host 'No hay commits locales pendientes de subir.' -ForegroundColor Yellow
        exit 0
    }
}

Write-Host 'Subiendo cambios a origin/main...' -ForegroundColor Cyan
git push origin main
if ($LASTEXITCODE -ne 0) {
    Write-Host 'El push falló. No se usó force; revisa si hay cambios remotos pendientes.' -ForegroundColor Red
    exit 1
}

Write-Host 'Cambios subidos correctamente.' -ForegroundColor Green
