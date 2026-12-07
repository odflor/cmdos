param(
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin',
    [ValidateSet(128, 256, 512, 1024, 2048, 4096, 8192, 16384)]
    [int] $ReuSize = 16384,
    [ValidateSet('en', 'es')]
    [string] $Language = 'en'
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (!$PSBoundParameters.ContainsKey('ViceBin') -and !(Test-Path "$ViceBin\x128.exe")) {
    $ViceBin = 'C:\GTK3VICE-3.7-win32\bin'
}
$vice = Join-Path $ViceBin 'x128.exe'
$image = if ($Language -eq 'es') { 'cmd-os-es.d71' } else { 'cmd-os.d71' }
$disk = Join-Path $projectRoot "build\$image"
$musicDisk = Join-Path $projectRoot 'build\music.d71'

if (-not (Test-Path $disk)) {
    & (Join-Path $projectRoot 'build.ps1') -ViceBin $ViceBin -Language $Language
}

if (!(Test-Path $musicDisk)) {
    & (Join-Path $projectRoot 'tools\make-music-disk.ps1') -ViceBin $ViceBin
}

# Use matching PC and Commodore function key labels.
& $vice -keymap 0 -drive8type 1571 -8 $disk -drive9type 1571 -9 $musicDisk `
    -sidextra 1 -sid2address 0xd420 -VDC16KB -80col -reu -reusize $ReuSize
