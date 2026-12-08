param(
    [string] $ViceBin,
    [string[]] $ViceArguments
)

# Reuse the launcher configuration for the music disk and second SID.
& (Join-Path $PSScriptRoot 'run-vice.ps1') @PSBoundParameters -Language es
