# Run from PowerShell with cc65, cl65 and sim65 on PATH.
param([switch]$Benchmark)
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    . "$PSScriptRoot/basic-outline.ps1"
    New-Item -ItemType Directory -Force build | Out-Null
    function Invoke-BasicCheck($files,$name,$arguments) {
        & cl65 -t sim6502 -O -I src/apps -o "build/$name.bin" @files
        if ($LASTEXITCODE) { throw "Cannot build $name" }
        & sim65 "build/$name.bin" @arguments
        if ($LASTEXITCODE) { throw "$name failed" }
    }
    & cc65 -t sim6502 -O -I src/apps -o build/test-compiler.s src/apps/basic-compile.c
    if ($LASTEXITCODE) { throw 'Cannot compile BASCOMP tests' }
    [BasicOutline]::Run((Resolve-Path build/test-compiler.s).Path)
    # The VM, compiler, program arena and tests must all fit in 64 KiB.
    & cc65 -t sim6502 -O -I src/apps -o build/test-fast.s tools/test-basic-fast.c
    if ($LASTEXITCODE) { throw 'Cannot compile the runtime tests' }
    [BasicOutline]::Run((Resolve-Path build/test-fast.s).Path)
    Invoke-BasicCheck @('build/test-fast.s','build/test-compiler.s','src/apps/basic-fast.s') test-fast @()
    Invoke-BasicCheck @('tools/test-basic-import.c','src/apps/basic-import.c') test-imp @()
    Invoke-BasicCheck @('tools/test-basic.c','src/apps/basic-compile.c') test-basic @('examples/basic/circuit.bas','examples/basic/sky-arc.bas')
    Invoke-BasicCheck @('tools/test-basic.c','build/test-compiler.s') test-compact @('examples/basic/circuit.bas','examples/basic/sky-arc.bas')
    Invoke-BasicCheck @('tools/test-basic-migration.c','src/apps/basic-import.c','build/test-compiler.s') test-migration @()
    if ($Benchmark) {
        & cc65 --version
        function Measure-BasicCycles($mode,$test) {
            $cycles=foreach ($runs in 1,2) {
                $log=& sim65 -c build/test-fast.bin $mode $runs $test
                if ($LASTEXITCODE -or "$log" -notmatch '(\d+) cycles') {
                    throw "Invalid benchmark result for $mode/$test ($runs runs): $log"
                }
                [long]$Matches[1]
            }
            $cycles[1]-$cycles[0]
        }
        $cases='Integer increment','Single sum','String conversion'
        foreach ($test in 1,2,3) {
            $normal=Measure-BasicCycles r $test
            $fast=Measure-BasicCycles f $test
            [pscustomobject]@{Case=$cases[$test-1];Iterations=1000;Reference=$normal;Optimized=$fast;Ratio=[math]::Round($normal/$fast,2)}
        }
    }
} finally {
    Pop-Location
}
