param(
    [string] $Cc65Bin = 'D:\temp\cc65\bin',
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin',
    [ValidateSet('A','B','C','D')][string] $SystemDrive = 'A',
    [string] $ImageName = 'cmd-os.d71'
)

$ErrorActionPreference = 'Stop'
$systemDevice = 8 + 'ABCD'.IndexOf($SystemDrive.ToUpperInvariant())

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (!$PSBoundParameters.ContainsKey('Cc65Bin') -and !(Test-Path "$Cc65Bin\cl65.exe")) {
    $Cc65Bin = 'C:\cc65\bin'
}
if (!$PSBoundParameters.ContainsKey('ViceBin') -and !(Test-Path "$ViceBin\c1541.exe")) {
    $ViceBin = 'C:\GTK3VICE-3.7-win32\bin'
}
$imageDir = Join-Path $projectRoot 'build'
$buildDir = $imageDir
$languageId = 1
$source = Join-Path $projectRoot 'src\cmdos.c'
$program = Join-Path $buildDir 'kernel.prg'
$boot = Join-Path $buildDir 'boot.prg'
$shell = Join-Path $buildDir 'shell.raw'
$shellImage = Join-Path $buildDir 'shell.bin'
$map = Join-Path $buildDir 'boot.map'
$kernelLabels = Join-Path $buildDir 'kernel.lbl'
$memoryInclude = Join-Path $buildDir 'cmdos-memory.inc'
$appCrt0 = Join-Path $projectRoot 'src\runtime\cmdos-app-crt0.s'
$shellCfg = Join-Path $projectRoot 'cfg\cmdos-shell.cfg'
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

# A persisted session contains executable code and a saved kernel call context.
$inputs = Get-ChildItem -LiteralPath (Join-Path $projectRoot 'src'), (Join-Path $projectRoot 'cfg') -Recurse -File |
    Where-Object { $_.Extension -in '.c', '.h', '.s', '.cfg', '.inc' } |
    Sort-Object FullName
$fingerprint = ($inputs | Get-FileHash | ForEach-Object Hash) -join ''
$fingerprint += (Get-FileHash -LiteralPath $PSCommandPath).Hash + "$systemDevice" + (Get-FileHash -LiteralPath $cl65).Hash
$sha = [Security.Cryptography.SHA256]::Create()
try {
    $digest = $sha.ComputeHash([Text.Encoding]::ASCII.GetBytes($fingerprint))
} finally {
    $sha.Dispose()
}
$tag = [BitConverter]::ToString($digest, 0, 4).Replace('-', '')

$kernelCfg = Join-Path $projectRoot 'cfg\cmdos.cfg'
& $cl65 -t c128 -Or -D "SYSTEM_DEVICE=$systemDevice" -D CMDOS_DISPLAY_BOX -D "CMDOS_BUILD_TAG=0x${tag}UL" -C $kernelCfg -m $map -Ln $kernelLabels -o $program `
    (Join-Path $projectRoot 'src\runtime\cmdos-crt0.s') $source `
    (Join-Path $projectRoot 'src\lib\cmdosk-tui.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-dispatch.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-disk.c') `
    (Join-Path $projectRoot 'src\kernel\image-name.s') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-directory.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-copy.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-swap.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-sessions.c') `
    (Join-Path $projectRoot 'src\kernel\cmdosk-bank1.c') `
    (Join-Path $projectRoot 'src\kernel\bank1-gate.s') `
    (Join-Path $projectRoot 'src\kernel\reu-volume.c') `
    (Join-Path $projectRoot 'src\kernel\vdc-probe.s')
if ($LASTEXITCODE -ne 0) { throw "CC65 no pudo compilar CMD-OS." }

function Get-LinkAddress([string] $Labels, [string] $Symbol) {
    $match = [regex]::Match([IO.File]::ReadAllText($Labels),
        ('(?m)^al ([0-9A-Fa-f]+) \.' + [regex]::Escape($Symbol) + '\s*$'))
    if (!$match.Success) { throw "Falta $Symbol en $Labels." }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
}

$shellStart = Get-LinkAddress $kernelLabels '_cmdos_shell_start'
$historyStart = Get-LinkAddress $kernelLabels '_cmdos_shell_history'
$stackTop = Get-LinkAddress $kernelLabels '_cmdos_kernel_stack_top'
Write-Host ('UI start ${0:X4}, history ${1:X4}' -f $shellStart,$historyStart)
if ($historyStart + 0x50 -gt 0xBA00) { throw "History overlaps batch frames by $($historyStart + 0x50 - 0xBA00) bytes" }
$stackStart = $stackTop - 0x03AE
$shellBase = '-D,__SHELL_START__=0x{0:X4}' -f $shellStart
# Share stateless cc65 routines in Bank 0. Keep startup, constructors,
# BSS initialization and application-specific data private.
$sharedNames = @'
aslax1 aslax2 aslax4 shlax1 shlax2 shlax4 decsp8 incsp8 _cclear _cclearxy tosudivax tosudiva0 tosumodax tosumoda0 udiv16 udiv16by8a popsargsudiv16
_krnl_tui_box _krnl_tui_reset _krnl_tui_text_span _krnl_bank1_run _krnl_bank1_fetch _krnl_bank1_store _krnl_aux_store _krnl_aux_fetch
_chlinexy _chline _cputsxy _cputs _gotoxy gotoxy _cursor _revers _textcolor _clrscr _bgcolor _cgetc _stricmp _strcasecmp _memset _memcmp _utoa
_ltoa _ultoa _memcpy _memmove _strcat _strchr _strcmp _strcpy _strncpy _strlen _strlen_ptr4 _strncasecmp _strnicmp _strpbrk _strrchr _strspn
addeq0sp addeqysp addysp addysp1 axlong axulong bnega bnegax booleq boolge boolgt boolle boollt boolne booluge boolugt boolule boolult
callax ctypemask ctypemaskdirect decax1 decaxy decsp1 decsp2 decsp3 decsp4 decsp6 incax1 incax2 incax3 incax4 incax5 incaxy incsp1 incsp2 incsp3 incsp4 incsp5 incsp6 incsp7
ldax0sp ldaxi ldaxidx ldaxysp ldeax0sp ldeaxysp ldptr10sp ldptr1ysp leaa0sp leaaxsp memcpy_getparams memcpy_upwards mul8x16 mul8x16a negeax popax popptr1
push0 push0ax pusha pusha0 pusha0sp pushax pushaysp pusheax pushl0 pushptr1idx pushw pushw0sp pushwidx pushwysp staspidx stax0sp staxspidx staxysp subeq0sp subeqysp subysp
tosadda0 tosaddax tosicmp tosicmp0 tosmula0 tossuba0 tossubax tosumula0
'@ -split '\s+'
$sharedRuntime = Join-Path $buildDir 'shell-runtime.s'
Get-Content -LiteralPath $kernelLabels | ForEach-Object {
    if ($_ -cmatch '^al ([0-9A-F]+) \.([a-z_][a-z_0-9]*)$' -and $Matches[2] -cin $sharedNames) {
        $address = [Convert]::ToInt32($Matches[1],16)
        if ($address -ge 0x1400 -and $address -lt $shellStart) {
            '.export {0} : absolute = ${1:X4}' -f $Matches[2],$address
        }
    }
} | Sort-Object -Unique | Set-Content -LiteralPath $sharedRuntime -Encoding Ascii

$probe = Join-Path $buildDir 'ramprobe.prg'
& $cl65 -t c128 -Wl $shellBase -C (Join-Path $projectRoot 'cfg\cmdos-probe.cfg') -o $probe `
    (Join-Path $projectRoot 'src\runtime\expanded-probe.s') `
    (Join-Path $projectRoot 'src\kernel\reu.s') `
    (Join-Path $projectRoot 'src\runtime\geo-probe.s')
if ($LASTEXITCODE) { throw 'CC65 no pudo compilar el detector de memoria expandida.' }
$probeSize = (Get-Item -LiteralPath $probe).Length - 2
& $cl65 -t c128 -Or -D "SYSTEM_DEVICE=$systemDevice" -Wl $shellBase -Wl '-D,__STACKSIZE__=0x0380' -C $shellCfg -o $shell `
    (Join-Path $projectRoot 'src\apps\shell.c') $appCrt0 $sharedRuntime
if ($LASTEXITCODE -ne 0) { throw 'CC65 no pudo compilar el interprete.' }
$shellSize = (Get-Item -LiteralPath $shell).Length
if ($shellStart + $shellSize -gt 0xB380) { throw "Shell overlaps BOOT by $($shellStart + $shellSize - 0xB380) bytes" }
[IO.File]::WriteAllBytes($shellImage, [byte[]](@($languageId) + [BitConverter]::GetBytes([Convert]::ToUInt32($tag,16)) + [IO.File]::ReadAllBytes($shell)))


# Private raw Bank 1 overlay. Pad to fixed-size mailbox transfers.
$ultimate = Join-Path $buildDir '1541u2.drv'
& $cl65 -t c128 -O -D "SYSTEM_DEVICE=$systemDevice" -C $bank1Cfg -o $ultimate -Ln (Join-Path $buildDir 'ultimate.lbl') (Join-Path $projectRoot 'src\apps\ultimate.c') $bank1Crt0
if ($LASTEXITCODE) { throw 'Ultimate driver build failed.' }
$bytes = [IO.File]::ReadAllBytes($ultimate)
$chunks = [int][Math]::Ceiling($bytes.Length / 128.0)
$bytes = [byte[]]($bytes + [byte[]]::new($chunks * 128 - $bytes.Length))
[IO.File]::WriteAllBytes($ultimate,$bytes)
$sum = [int](($bytes | Measure-Object -Sum).Sum) -band 65535
@("chunks = $chunks", "checksum = $sum") | Set-Content (Join-Path $buildDir 'ultimate-size.inc') -Encoding Ascii

$navi = Join-Path $buildDir 'navi.raw'
$naviImage = Join-Path $buildDir 'navi.bin'
# NAVI uses a 640-byte C stack. Its private driver has its own Bank 1 stack.
& $cl65 -t c128 -Or -D "SYSTEM_DEVICE=$systemDevice" -D CMDOS_DISPLAY_BOX -Wl $shellBase -Wl '-D,__STACKSIZE__=0x0280' -C $shellCfg -o $navi -m (Join-Path $buildDir 'navi.map') `
    (Join-Path $projectRoot 'src\apps\navi.c') --asm-include-dir $buildDir (Join-Path $projectRoot 'src\apps\navi-ultimate.s') $appCrt0 $sharedRuntime `
    (Join-Path $projectRoot 'src\lib\tui-service.c') (Join-Path $projectRoot 'src\lib\cmdosk-menu.c')
if ($LASTEXITCODE) { throw 'NAVI does not fit the resident interface window.' }
[IO.File]::WriteAllBytes($naviImage, [byte[]](@($languageId) + [BitConverter]::GetBytes([Convert]::ToUInt32($tag,16)) + [IO.File]::ReadAllBytes($navi)))

# Resolve circular dependency: overlays link against kernel addresses, and
# the kernel needs their final extents and checksums before loading either.
$binary = [IO.File]::ReadAllBytes($program)
$sizes = (Get-LinkAddress $kernelLabels '_ui_sizes') - 0x13FE
$checks = (Get-LinkAddress $kernelLabels '_ui_checks') - 0x13FE
foreach ($module in $shell,$navi) {
    $bytes = [IO.File]::ReadAllBytes($module)
    $a = $b = 0
    foreach ($byte in $bytes) {
        $a = ($a + $byte) -band 255
        $b = ($b + $a) -band 255
    }
    [BitConverter]::GetBytes([uint16]$bytes.Length).CopyTo($binary,$sizes)
    $binary[$checks] = $a
    $binary[$checks+1] = $b
    $sizes += 2
    $checks += 2
}
[IO.File]::WriteAllBytes($program,$binary)

$kernelSize = (Get-Item -LiteralPath $program).Length - 2
& $cl65 -t c128 -O -D "SYSTEM_DEVICE=$systemDevice" -D "CMDOS_BUILD_TAG=0x${tag}UL" -D "KERNEL_IMAGE_SIZE=$kernelSize" -D "SHELL_IMAGE_SIZE=$shellSize" `
    -D ('CMDOS_SHELL_START=0x{0:X4}u' -f $shellStart) `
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
$memoryRows = foreach ($segment in $segments) {
    $name, $start, $end, $size = $segment.Groups[1..4].Value
    if ($name -notin 'LOADADDR','VICSTATE' -and $size -ne '000000') {
        $endAddress = [Convert]::ToInt32($end, 16)
        if ($endAddress -ge $shellStart) {
            throw "El segmento $name del kernel invade la zona del interprete."
        }
        '    {{ "{0}", 0x{1}, 0x{2}, 0 }},' -f $name, $start, $end
    }
}
$memoryRows += @(
    # One row keeps Bank 0 on a single 80x25 display.
    '    { TXT_MEM_VIC_BACKUP, 0x0400, 0x07F4, 0 },'
    '    { "M: DRV", 0x1300, 0x13FF, 0 },'
    ('    {{ TXT_MEM_SHELL_WINDOW, 0x{0:X4}, 0x{1:X4}, 0 }},' -f $shellStart, ($historyStart - 1))
    ('    {{ "HISTORY", 0x{0:X4}, 0x{1:X4}, 0 }},' -f $historyStart, ($historyStart + 0x4F))
    '    { "CLIPBOARD", 0xC000, 0xC1FF, 0 },'
    '    { "Auxiliary RAM under ROM (free)", 0xC200, 0xCFFF, 1 },'
    '    { "CLI matches / NAVI viewer", 0xE000, 0xF0EE, 0 },'
    '    { "Auxiliary RAM under ROM (free)", 0xF0EF, 0xFEFF, 1 },'
    ('    {{ TXT_MEM_KERNEL_STACK, 0x{0:X4}, 0x{1:X4}, 0 }},' -f $stackStart, ($stackTop - 1))
    # The boot loader runs in this range before releasing it to CMD-OS.
    ('    {{ TXT_MEM_FREE, 0x{0:X4}, 0x{1:X4}, 1 }},' -f ($historyStart + 0x50), 0xB9FF)
    '    { "BATCH", 0xBA00, 0xBB31, 0 },'
    '    { "IEC PATHS", 0xBB32, 0xBC31, 0 },'
    ('    {{ TXT_MEM_FREE, 0x{0:X4}, 0x{1:X4}, 1 }},' -f 0xBC32, ($stackStart - 1))
)
Set-Content -LiteralPath $memoryInclude -Value ($memoryRows | Sort-Object {
    [Convert]::ToInt32([regex]::Match($_, '0x([0-9A-F]+)').Groups[1].Value, 16)
}) -Encoding Ascii

function Get-AppRamSize([string] $Labels, [int] $LoadAddress) {
    return (Get-LinkAddress $Labels '__APP_STACK_TOP__') - $LoadAddress
}

$tuiDisplay = Join-Path $projectRoot 'src\lib\cmdosk-tui.c'
$tuiDialogs = Join-Path $projectRoot 'src\lib\tui-service.c'
$tuiMenus = @('cmdosk-menu.c', 'cmdosk-picker.c', 'cmdosk-picker-filter.s' | ForEach-Object {
    Join-Path $projectRoot "src\lib\$_"
})
$musicSource = Join-Path $projectRoot 'src\apps\music.c'
$sidplayerSource = Join-Path $projectRoot 'src\apps\sidplayer.c'
foreach ($app in 'hello', 'mem', 'ver', 'chkdsk', 'help', 'run128', 'run64') {
    $appSource = Join-Path $projectRoot "src\apps\$app.c"
    $appRaw = Join-Path $buildDir "$app.raw"
    $appCmd = Join-Path $buildDir "$app.cmd"
    $labels = Join-Path $buildDir "$app.lbl"
    $extraSources = @()
    $appFlags = @()
    if ($app -eq 'help') { $extraSources += $tuiDisplay }
    if ($app -eq 'chkdsk') {
        $extraSources += Join-Path $projectRoot 'src\apps\chkdsk-reu.c'
    }
    if ($app -in 'run128', 'run64') {
        $appSource = Join-Path $projectRoot 'src\apps\run-native.c'
        $mode = $app.Substring(3)
        $extraSources += Join-Path $projectRoot "src\runtime\cmdos-native$mode.s"
        if ($app -eq 'run64') { $appFlags = @('-D', 'CMDOS_RUN64') }
    }
    & $cl65 -t c128 -O @appFlags -Wa '-D,CMDOS_APP_INITLIB=1' -I $buildDir -C $bank1Cfg -Ln $labels -o $appRaw $appSource $bank1Crt0 @extraSources
    if ($LASTEXITCODE -ne 0) { throw "CC65 no pudo compilar la aplicacion $app." }

    & (Join-Path $projectRoot 'tools\make-cmd-program.ps1') `
        -InputFile $appRaw -OutputFile $appCmd -Bank BANK1 -LoadAddress 0x1000 -RamSize (Get-AppRamSize $labels 0x1000) -LanguageId $languageId -KeepScreen `
        -BatchCommand:($app -in 'ver','chkdsk','run64','run128') -PauseInNavi:($app -in 'ver','chkdsk','run64','run128')
}

$runtimeConstants = @()
foreach ($machine in 'c64','c128') {
    $base = if ($machine -eq 'c64') { 0x0801 } else { 0x1C01 }
    $stub = 12
    $lib = Join-Path $buildDir ("bas" + $machine.Substring(1) + ".lib")
    $nativeLabels = Join-Path $buildDir "$machine-runtime.lbl"
    & $cl65 -t $machine -O -D BASIC_NATIVE -Wl "-D,BASE=$base" -Wl "-D,STUB=$stub" -C (Join-Path $projectRoot 'cfg\basic-native.cfg') -Ln $nativeLabels -o $lib (Join-Path $projectRoot 'src\apps\basic-native.c') (Join-Path $projectRoot 'src\apps\basic-vm.c') (Join-Path $projectRoot 'src\apps\basic-fast.s')
    if ($LASTEXITCODE) { throw "Cannot build $machine BASIC runtime" }
    $runtime = [IO.File]::ReadAllBytes($lib)
    $runtimeSum = [int](($runtime | Measure-Object -Sum).Sum) -band 65535
    $runtimeConstants += "#define $($machine.ToUpperInvariant())_SIZE $($runtime.Length)u"
    $runtimeConstants += "#define $($machine.ToUpperInvariant())_SUM $($runtimeSum)u"
    if ((Get-LinkAddress $nativeLabels '__PAYLOAD_RUN__') -ne ($base + (Get-Item $lib).Length - 2)) { throw "Invalid $machine payload offset" }
}

$runtimeConstants | Set-Content (Join-Path $buildDir 'basic-runtime.h') -Encoding ascii
foreach ($app in 'edit', 'compose', 'basimp', 'bascomp', 'basrun', 'play') {
    $appRaw = Join-Path $buildDir "$app.raw"
    $appCmd = Join-Path $buildDir "$app.cmd"
    $labels = Join-Path $buildDir "$app.lbl"
    $extraSources = @((Join-Path $projectRoot 'src\apps\file-progress.c'))
    $linkFlags = @()
    $appFlags = @()
    $packageFlags = @{}
    $source = Join-Path $projectRoot "src\apps\$app.c"
    if ($app -eq 'compose') {
        # Keep the complete song buffer and the 512-byte stack within 44 KiB.
        $appFlags += '-Or'
        $extraSources += @($musicSource, $sidplayerSource)
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x0200')
    } elseif ($app -eq 'edit') {
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x01C0')
    } elseif ($app -eq 'basimp') {
        $appFlags += @('-D','CMDOS_BASIMP')
        $extraSources += Join-Path $projectRoot 'src\apps\basic-import.c'
    } elseif ($app -eq 'bascomp') {
        $appFlags = @('-D', 'CMDOS_BASCOMP', '-D', 'CMDOS_DISPLAY_BOX')
        $extraSources += @($tuiDialogs, (Join-Path $projectRoot 'src\apps\basic-compile.c'))
    } elseif ($app -eq 'play') {
        $extraSources = @($musicSource, $sidplayerSource, $tuiDialogs, $tuiMenus[0])
        $appFlags = @('-Or', '-D', 'MUS_PLAYER', '-D', 'CMDOS_DISPLAY_BOX')
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x0200')
        $packageFlags.KeepScreen = $true
        $packageFlags.BatchCommand = $true
    } else {
        $extraSources = @((Join-Path $projectRoot 'src\apps\basic-vm.c'), (Join-Path $projectRoot 'src\apps\basic-fast.s'))
    }
    $extraSources += $tuiDisplay
    if ($app -in 'edit', 'basimp', 'bascomp', 'basrun') { $appFlags += "-DSYSTEM_DEVICE=$systemDevice" }
    if ($app -eq 'edit') {
        $extraSources += @((Join-Path $projectRoot 'src\apps\edit-row.s'))
    }
    if ($app -in 'edit', 'compose', 'basimp') {
        $extraSources += @($tuiDialogs) + $tuiMenus
        $appFlags += @('-D', 'CMDOS_DISPLAY_BOX')
    }
    & $cl65 -t c128 -O @linkFlags @appFlags -I $buildDir -C $bank1Cfg -Ln $labels -o $appRaw `
        $source $bank1Crt0 @extraSources
    if ($LASTEXITCODE -ne 0) { throw "CC65 no pudo compilar $app." }
    & (Join-Path $projectRoot 'tools\make-cmd-program.ps1') `
        -InputFile $appRaw -OutputFile $appCmd -Bank BANK1 -LoadAddress 0x1000 `
        -RamSize (Get-AppRamSize $labels 0x1000) -LanguageId $languageId @packageFlags
}

& $cl65 -t c128 -Wa "-D,SYSTEM_DEVICE=$systemDevice" -C (Join-Path $projectRoot 'cfg\cmdos-boot-sector.cfg') -o $bootSector `
    (Join-Path $projectRoot 'src\runtime\cmdos-boot-sector.s')
if ($LASTEXITCODE -ne 0) { throw 'CC65 no pudo compilar el sector de autoboot.' }

if (Test-Path $disk) { Remove-Item -LiteralPath $disk -Force }
$c1541 = Join-Path $viceBin 'c1541.exe'
& $c1541 -format 'cmd-os,co' d71 $disk
if ($LASTEXITCODE -ne 0) { throw 'VICE c1541 no pudo formatear la imagen D71.' }
& (Join-Path $projectRoot 'tools\make-boot-sector.ps1') -DiskImage $disk -BootSector $bootSector

& $c1541 -attach $disk `
    -write $boot boot `
    -write $program kernel `
    -write $shellImage shell `
    -write $probe ramprobe `
    -write (Join-Path $buildDir 'reu.drv') reu.drv `
    -write (Join-Path $buildDir 'geo.drv') geo.drv `
    -write (Join-Path $buildDir 'hello.cmd') hello.cmd `
    -write (Join-Path $buildDir 'mem.cmd') mem.cmd `
    -write (Join-Path $buildDir 'chkdsk.cmd') chkdsk.cmd `
    -write (Join-Path $buildDir 'ver.cmd') ver.cmd `
    -write (Join-Path $buildDir 'help.cmd') help.cmd `
    -write (Join-Path $buildDir 'run128.cmd') run128.cmd `
    -write (Join-Path $buildDir 'run64.cmd') run64.cmd `
    -write (Join-Path $buildDir 'edit.cmd') edit.cmd `
    -write (Join-Path $buildDir 'compose.cmd') compose.cmd `
    -write (Join-Path $buildDir 'bas64.lib') bas64.lib `
    -write (Join-Path $buildDir 'bas128.lib') bas128.lib `
    -write (Join-Path $buildDir 'basimp.cmd') basimp.cmd `
    -write (Join-Path $buildDir 'bascomp.cmd') bascomp.cmd `
    -write (Join-Path $buildDir 'basrun.cmd') basrun.cmd `
    -write (Join-Path $projectRoot 'examples\basic\circuit.bas') circuit.bas `
    -write (Join-Path $projectRoot 'examples\basic\sky-arc.bas') sky-arc.bas `
    -write $ultimate 1541u2.drv `
    -write $naviImage navi `
    -write (Join-Path $buildDir 'play.cmd') play.cmd
if ($LASTEXITCODE -ne 0) { throw "VICE c1541 no pudo crear la imagen D71." }

# c1541 -write imports raw host files as PRG. Mark the private driver, native libraries and BASIC sources as SEQ
# in the directory, leaving their byte streams and block chains intact.
$sourceNames = @('CIRCUIT.BAS', 'SKY-ARC.BAS', '1541U2.DRV', 'BAS64.LIB', 'BAS128.LIB')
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
if ($sourceNames.Count) { throw "Faltan archivos SEQ en el directorio D71: $sourceNames" }
[IO.File]::WriteAllBytes($disk, $image)

Write-Host "Imagen creada: $disk"
Write-Host 'Start VICE with run-vice'
if (!$PSBoundParameters.ContainsKey('ImageName')) {
    & (Join-Path $projectRoot 'tools\make-music-disk.ps1') -ViceBin $ViceBin
}
