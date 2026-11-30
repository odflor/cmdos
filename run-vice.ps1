param(
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin',
    [ValidateSet(128, 256, 512, 1024, 2048, 4096, 8192, 16384)]
    [int] $ReuSize = 16384,
    [ValidateSet('en', 'es')]
    [string] $Language = 'en'
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$vice = Join-Path $ViceBin 'x128.exe'
$image = if ($Language -eq 'es') { 'cmd-os-es.d71' } else { 'cmd-os.d71' }
$disk = Join-Path $projectRoot "build\$image"

if (-not (Test-Path $disk)) {
    & (Join-Path $projectRoot 'build.ps1') -ViceBin $ViceBin -Language $Language
}

& $vice -drive8type 1571 -8 $disk -VDC16KB -80col -reu -reusize $ReuSize
