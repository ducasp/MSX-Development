[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('BASELINE', 'NEW', 'A', 'B', 'C', 'P')]
    [string]$Batch,

    [Parameter(Mandatory = $true)]
    [string]$Label,

    [string]$RepoRoot = ''
)

$ErrorActionPreference = 'Stop'

if (-not $RepoRoot) {
    $RepoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..\..')).Path
}

& (Join-Path $PSScriptRoot 'check_ans.ps1') -TestsDir (Join-Path $RepoRoot 'SDCC\MSX2ANSI\TESTS')
& (Join-Path $PSScriptRoot 'snapshot_build.ps1') -Label $Label -RepoRoot $RepoRoot
& (Join-Path $PSScriptRoot 'prepare_batch.ps1') -Batch $Batch -Label $Label -RepoRoot $RepoRoot

Write-Host ''
Write-Host "Copy the contents of SDCC\BIN\$Batch-$Label to the MSX, run the tests, then fill results.csv." -ForegroundColor Cyan
