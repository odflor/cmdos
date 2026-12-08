param(
    [string] $Cc65Bin = 'D:\temp\cc65\bin',
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin',
    [string] $ImageName = '',
    [ValidateSet('all', 'en', 'es')]
    [string] $Language = 'all'
)

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (!$PSBoundParameters.ContainsKey('Cc65Bin') -and !(Test-Path "$Cc65Bin\cl65.exe")) {
    $Cc65Bin = 'C:\cc65\bin'
}
if (!$PSBoundParameters.ContainsKey('ViceBin') -and !(Test-Path "$ViceBin\c1541.exe")) {
    $ViceBin = 'C:\GTK3VICE-3.7-win32\bin'
}
if ($Language -eq 'all') {
    if ($ImageName) {
        if ($PSBoundParameters.ContainsKey('Language')) { throw 'ImageName requiere un solo idioma.' }
        $Language = 'en'
    } else {
        foreach ($edition in 'en', 'es') {
            & $PSCommandPath -Cc65Bin $Cc65Bin -ViceBin $ViceBin -Language $edition
        }
        & (Join-Path $projectRoot 'tools\make-music-disk.ps1') -ViceBin $ViceBin
        return
    }
}
$imageDir = Join-Path $projectRoot 'build'
$buildDir = $imageDir
$languageId = 1
$localeFlags = @()
if ($Language -eq 'es') {
    $buildDir = Join-Path $imageDir 'es'
    $languageId = 2
    $localeFlags = @('-D', 'CMDOS_SPANISH')
}
if (!$ImageName) {
    $ImageName = if ($languageId -eq 1) { 'cmd-os.d71' } else { 'cmd-os-es.d71' }
}
$source = Join-Path $projectRoot 'src\cmdos.c'
$program = Join-Path $buildDir 'kernel.prg'
$boot = Join-Path $buildDir 'boot.prg'
$shell = Join-Path $buildDir 'shell.raw'
$shellImage = Join-Path $buildDir 'shell.bin'
$map = Join-Path $buildDir 'boot.map'
$memoryInclude = Join-Path $buildDir 'cmdos-memory.inc'
$appCrt0 = Join-Path $projectRoot 'src\runtime\cmdos-app-crt0.s'
$appCfg = Join-Path $projectRoot 'cfg\cmdos-app-bank0.cfg'
$bank1Cfg = Join-Path $projectRoot 'cfg\cmdos-app-bank1.cfg'
$bank1Crt0 = Join-Path $projectRoot 'src\runtime\cmdos-bank1-crt0.s'
if ($ImageName -notmatch '^[\w-]+\.d71$') { throw 'Indica un nombre de imagen D71.' }
$disk = Join-Path $imageDir $ImageName
$bootSector = Join-Path $buildDir 'boot-sector.bin'

New-Item -ItemType Directory -Force $buildDir | Out-Null

$cl65 = Join-Path $Cc65Bin 'cl65.exe'
foreach ($driver in 'reu', 'geo') {
    & $cl65 -t c128 -C (Join-Path $projectRoot 'cfg\cmdos-expanded.cfg') `
        -o (Join-Path $buildDir "$driver.drv") (Join-Path $projectRoot "src\kernel\expanded-$driver.s")
    if ($LASTEXITCODE) { throw "CC65 no pudo compilar $driver.drv." }
}
$reuDriverSize = (Get-Item (Join-Path $buildDir 'reu.drv')).Length - 2
$geoDriverSize = (Get-Item (Join-Path $buildDir 'geo.drv')).Length - 2
$probe = Join-Path $buildDir 'ramprobe.prg'
& $cl65 -t c128 -C (Join-Path $projectRoot 'cfg\cmdos-probe.cfg') -o $probe `
    (Join-Path $projectRoot 'src\runtime\expanded-probe.s') `
    (Join-Path $projectRoot 'src\kernel\reu.s') `
    (Join-Path $projectRoot 'src\runtime\geo-probe.s')
if ($LASTEXITCODE) { throw 'CC65 no pudo compilar el detector de memoria expandida.' }
$probeSize = (Get-Item -LiteralPath $probe).Length - 2
& $cl65 -t c128 -O @localeFlags -Wl '-D,__STACKSIZE__=0x0380' -C $appCfg -o $shell `
    (Join-Path $projectRoot 'src\apps\shell.c') $appCrt0
if ($LASTEXITCODE -ne 0) { throw 'CC65 no pudo compilar el interprete.' }
$shellSize = (Get-Item -LiteralPath $shell).Length
if ($shellSize -gt (0xB380 - 0x7400)) {
    throw 'El interprete invade el cargador durante el arranque.'
}
[IO.File]::WriteAllBytes($shellImage, [byte[]](@($languageId) + [IO.File]::ReadAllBytes($shell)))

# A persisted session contains executable code and a saved kernel call context.
$otherCatalog = if ($languageId -eq 1) { 'es.h' } else { 'en.h' }
$inputs = Get-ChildItem -LiteralPath (Join-Path $projectRoot 'src'), (Join-Path $projectRoot 'cfg') -Recurse -File |
    Where-Object { $_.Extension -in '.c', '.h', '.s', '.cfg', '.inc' -and $_.Name -ne $otherCatalog } |
    Sort-Object FullName
$fingerprint = ($inputs | Get-FileHash | ForEach-Object Hash) -join ''
$fingerprint += (Get-FileHash -LiteralPath $cl65).Hash
$sha = [Security.Cryptography.SHA256]::Create()
try {
    $digest = $sha.ComputeHash([Text.Encoding]::ASCII.GetBytes($fingerprint))
} finally {
    $sha.Dispose()
}
$tag = [BitConverter]::ToString($digest, 0, 4).Replace('-', '')

& $cl65 -t c128 -Or @localeFlags -D "CMDOS_BUILD_TAG=0x${tag}UL" -D "SHELL_IMAGE_SIZE=$shellSize" -C (Join-Path $projectRoot 'cfg\cmdos.cfg') -m $map -o $program `
    (Join-Path $projectRoot 'src\runtime\cmdos-crt0.s') $source `
    (Join-Path $projectRoot 'src\kernel\cmdosk-dispatch.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-tui.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-picker.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-picker-filter.s') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-menu.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-disk.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-directory.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-copy.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-swap.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-sessions.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-bank1.c') `
    (Join-Path $projectRoot 'src\kernel\bank1-gate.s') `
    (Join-Path $projectRoot 'src\kernel\reu-volume.c') `
    (Join-Path $projectRoot 'src\kernel\vdc-probe.s')
if ($LASTEXITCODE -ne 0) { throw "CC65 no pudo compilar CMD-OS." }

$kernelSize = (Get-Item -LiteralPath $program).Length - 2
& $cl65 -t c128 -O @localeFlags -D "KERNEL_IMAGE_SIZE=$kernelSize" -D "SHELL_IMAGE_SIZE=$shellSize" `
    -D "REU_DRIVER_SIZE=$reuDriverSize" -D "GEO_DRIVER_SIZE=$geoDriverSize" -D "EXPANDED_PROBE_SIZE=$probeSize" `
    -C (Join-Path $projectRoot 'cfg\cmdos-boot.cfg') -o $boot `
    (Join-Path $projectRoot 'src\runtime\cmdos-boot-crt0.s') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-keyboard.s') `
    (Join-Path $projectRoot 'src\runtime\cmdos-boot.c')
if ($LASTEXITCODE -ne 0) { throw 'CC65 no pudo compilar BOOT.' }

# Extract the segment table; LOADADDR is the PRG file prefix, not a RAM segment.
$mapText = [IO.File]::ReadAllText($map)
$segmentTable = [regex]::Match($mapText, '(?ms)^Segment list:\s*\r?\n(.*?)^Exports list').Groups[1].Value
$segments = [regex]::Matches($segmentTable, '(?m)^([A-Z][A-Z0-9_]*)[ \t]+([0-9A-F]{6})[ \t]+([0-9A-F]{6})[ \t]+([0-9A-F]{6})[ \t]+[0-9A-F]{5}\s*$')
if ('STARTUP' -notin @($segments | ForEach-Object { $_.Groups[1].Value })) {
    throw 'No se pudo leer la tabla de segmentos de boot.map.'
}
$residentEnd = 0
$memoryRows = foreach ($segment in $segments) {
    $name, $start, $end, $size = $segment.Groups[1..4].Value
    if ($name -ne 'LOADADDR' -and $size -ne '000000') {
        $endAddress = [Convert]::ToInt32($end, 16)
        if ($endAddress -ge 0x7400) {
            throw "El segmento $name de CMD-OS invade la zona reservada para aplicaciones."
        }
        $residentEnd = [Math]::Max($residentEnd, $endAddress)
        '    {{ "{0}", 0x{1}, 0x{2}, 0 }},' -f $name, $start, $end
    }
}
if ($residentEnd -lt 0x73FF) {
    $memoryRows += '    {{ TXT_MEM_KERNEL_FREE, 0x{0:X4}, 0x73FF, 1 }},' -f ($residentEnd + 1)
}
$memoryRows += '    { TXT_MEM_VIC_BACKUP, 0x0400, 0x05F6, 0 },',
    '    { "M: DRV", 0x1300, 0x13FF, 0 },',
    '    { TXT_MEM_SHELL_WINDOW, 0x7400, 0xB7FF, 0 },',
    '    { TXT_MEM_KERNEL_STACK, 0xB800, 0xBFFF, 0 },'
Set-Content -LiteralPath $memoryInclude -Value $memoryRows -Encoding Ascii

function Get-AppRamSize([string] $Labels, [int] $LoadAddress) {
    $match = [regex]::Match([IO.File]::ReadAllText($Labels),
        '(?m)^al ([0-9A-Fa-f]+) \.__APP_STACK_TOP__\s*$')
    if (-not $match.Success) { throw "Falta __APP_STACK_TOP__ en $Labels." }
    return [Convert]::ToInt32($match.Groups[1].Value, 16) - $LoadAddress
}

$musicSource = Join-Path $projectRoot 'src\apps\music.c'
$sidplayerSource = Join-Path $projectRoot 'src\apps\sidplayer.c'
foreach ($app in 'hello', 'mem', 'copy', 'chkdsk', 'help', 'run128', 'run64') {
    $appSource = Join-Path $projectRoot "src\apps\$app.c"
    $appRaw = Join-Path $buildDir "$app.raw"
    $appCmd = Join-Path $buildDir "$app.cmd"
    $labels = Join-Path $buildDir "$app.lbl"
    $extraSources = @()
    $appFlags = @()
    if ($app -eq 'chkdsk') {
        $extraSources += Join-Path $projectRoot 'src\apps\chkdsk-reu.c'
    }
    if ($app -in 'run128', 'run64') {
        $appSource = Join-Path $projectRoot 'src\apps\run-native.c'
        $mode = $app.Substring(3)
        $extraSources += Join-Path $projectRoot "src\runtime\cmdos-native$mode.s"
        if ($app -eq 'run64') { $appFlags = @('-D', 'CMDOS_RUN64') }
    }
    & $cl65 -t c128 -O @localeFlags @appFlags -I $buildDir -C $appCfg -Ln $labels -o $appRaw $appSource $appCrt0 @extraSources
    if ($LASTEXITCODE -ne 0) { throw "CC65 no pudo compilar la aplicacion $app." }

    & (Join-Path $projectRoot 'tools\make-cmd-program.ps1') `
        -InputFile $appRaw -OutputFile $appCmd -Bank BANK0 -RamSize (Get-AppRamSize $labels 0x7400) -LanguageId $languageId
}

foreach ($app in 'edit', 'compose', 'basic', 'basrun', 'play') {
    $appRaw = Join-Path $buildDir "$app.raw"
    $appCmd = Join-Path $buildDir "$app.cmd"
    $labels = Join-Path $buildDir "$app.lbl"
    $extraSources = @((Join-Path $projectRoot 'src\apps\file-progress.c'))
    $linkFlags = @()
    $appFlags = @()
    $packageFlags = @{}
    $source = Join-Path $projectRoot "src\apps\$app.c"
    if ($app -eq 'compose') {
        $extraSources += @($musicSource, $sidplayerSource)
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x0110')
    } elseif ($app -eq 'edit') {
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x0100')
    } elseif ($app -eq 'basic') {
        $source = Join-Path $projectRoot 'src\apps\edit.c'
        $appFlags = @('-D', 'CMDOS_BASIC_EDITOR')
        $extraSources += @((Join-Path $projectRoot 'src\apps\basic-compile.c'), (Join-Path $projectRoot 'src\apps\basic-vm.c'))
    } elseif ($app -eq 'play') {
        $extraSources = @($musicSource, $sidplayerSource)
        $appFlags = @('-D', 'MUS_PLAYER')
        $packageFlags.KeepScreen = $true
    } else {
        $extraSources = @((Join-Path $projectRoot 'src\apps\basic-vm.c'))
    }
    & $cl65 -t c128 -O @localeFlags @linkFlags @appFlags -C $bank1Cfg -Ln $labels -o $appRaw `
        $source $bank1Crt0 @extraSources
    if ($LASTEXITCODE -ne 0) { throw "CC65 no pudo compilar $app." }
    & (Join-Path $projectRoot 'tools\make-cmd-program.ps1') `
        -InputFile $appRaw -OutputFile $appCmd -Bank BANK1 -LoadAddress 0x1000 `
        -RamSize (Get-AppRamSize $labels 0x1000) -LanguageId $languageId @packageFlags
}

& $cl65 -t c128 -C (Join-Path $projectRoot 'cfg\cmdos-boot-sector.cfg') -o $bootSector `
    (Join-Path $projectRoot 'src\runtime\cmdos-boot-sector.s')
if ($LASTEXITCODE -ne 0) { throw 'CC65 no pudo compilar el sector de autoboot.' }

if (Test-Path $disk) { Remove-Item -LiteralPath $disk -Force }
$c1541 = Join-Path $viceBin 'c1541.exe'
& $c1541 -format 'cmd-os,co' d71 $disk `
    -write $boot boot `
    -write $program kernel `
    -write $shellImage shell `
    -write $probe ramprobe `
    -write (Join-Path $buildDir 'reu.drv') reu.drv `
    -write (Join-Path $buildDir 'geo.drv') geo.drv `
    -write (Join-Path $buildDir 'hello.cmd') hello.cmd `
    -write (Join-Path $buildDir 'mem.cmd') mem.cmd `
    -write (Join-Path $buildDir 'chkdsk.cmd') chkdsk.cmd `
    -write (Join-Path $buildDir 'copy.cmd') copy.cmd `
    -write (Join-Path $buildDir 'help.cmd') help.cmd `
    -write (Join-Path $buildDir 'run128.cmd') run128.cmd `
    -write (Join-Path $buildDir 'run64.cmd') run64.cmd `
    -write (Join-Path $buildDir 'edit.cmd') edit.cmd `
    -write (Join-Path $buildDir 'compose.cmd') compose.cmd `
    -write (Join-Path $buildDir 'basic.cmd') basic.cmd `
    -write (Join-Path $buildDir 'basrun.cmd') basrun.cmd `
    -write (Join-Path $projectRoot 'examples\basic\circuit.bas') circuit.bas `
    -write (Join-Path $projectRoot 'examples\basic\sky-arc.bas') sky-arc.bas `
    -write (Join-Path $buildDir 'play.cmd') play.cmd
if ($LASTEXITCODE -ne 0) { throw "VICE c1541 no pudo crear la imagen D71." }

# c1541 -write imports raw host files as PRG. Mark the BASIC sources as SEQ
# in the directory, leaving their byte streams and block chains intact.
$sourceNames = @('CIRCUIT.BAS', 'SKY-ARC.BAS')
$image = [IO.File]::ReadAllBytes($disk)
$directoryTrack = 357 * 256
$sector = 1
$visited = @{}
while (!$visited.ContainsKey($sector) -and $sector -gt 0 -and $sector -lt 19) {
    $visited[$sector] = $true
    $block = $directoryTrack + $sector * 256
    for ($slot = 0; $slot -lt 8; ++$slot) {
        $entry = $block + $slot * 32 + 2
        if ($image[$entry] -ne 0x82) { continue }
        $name = [Text.Encoding]::GetEncoding(28591).GetString($image, $entry + 3, 16).TrimEnd([char]0xa0)
        if ($name -in $sourceNames) {
            $image[$entry] = 0x81
            $sourceNames = @($sourceNames | Where-Object { $_ -ne $name })
        }
    }
    if ($image[$block] -ne 18) { break }
    $sector = [int]$image[$block + 1]
}
if ($sourceNames.Count) { throw "Faltan fuentes BASIC en el directorio D71: $sourceNames" }
[IO.File]::WriteAllBytes($disk, $image)

& (Join-Path $projectRoot 'tools\make-boot-sector.ps1') -DiskImage $disk -BootSector $bootSector
if ($LASTEXITCODE -ne 0) { throw "No se pudo instalar el sector de autoboot C128." }

Write-Host "Imagen creada: $disk"
if ($Language -eq 'es') { Write-Host 'Arranque de VICE: run-vice-es' }
else { Write-Host 'Arranque de VICE: run-vice' }
