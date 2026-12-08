param([string] $ViceHome = 'D:\Program Files (x86)\GTK3VICE-3.9-win64')
$ErrorActionPreference = 'Stop'
if (!$PSBoundParameters.ContainsKey('ViceHome') -and !(Test-Path "$ViceHome\bin\x128.exe")) {
    $ViceHome = if (Test-Path 'D:\temp\GTK3VICE-3.9-win64\bin\x128.exe') {
        'D:\temp\GTK3VICE-3.9-win64'
    } else { 'C:\GTK3VICE-3.7-win32' }
}
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$disk = Join-Path $root 'build\lander-c128.d64'
$x128 = Join-Path $ViceHome 'bin\x128.exe'
if (-not (Test-Path $disk)) { & (Join-Path $root 'build.ps1') -ViceHome $ViceHome }
if (!(Test-Path -LiteralPath $x128)) { throw "No se encontro VICE: $x128" }
& $x128 -80col -autostartprgmode 1 -autostart $disk | Out-Host
if ($LASTEXITCODE) { throw "VICE termino con codigo $LASTEXITCODE." }
