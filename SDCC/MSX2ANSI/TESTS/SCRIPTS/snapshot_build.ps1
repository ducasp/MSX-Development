[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Label,

    [string]$RepoRoot = '',
    [string]$OutputRoot = ''
)

$ErrorActionPreference = 'Stop'

if (-not $RepoRoot) {
    $RepoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..\..')).Path
}
if (-not $OutputRoot) {
    $OutputRoot = Join-Path $RepoRoot 'SDCC\MSX2ANSI\TESTS\RESULTS'
}

$binDir = Join-Path $RepoRoot 'SDCC\ANSDMP\bin\Release'
$libDir = Join-Path $RepoRoot 'SDCC\MSX2ANSI'
$outDir = Join-Path $OutputRoot "$Label\build"

New-Item -ItemType Directory -Path $outDir -Force | Out-Null

$com = Get-ChildItem -LiteralPath $binDir -Filter 'ANSDMP.COM' -File -ErrorAction SilentlyContinue |
    Select-Object -First 1
if (-not $com) {
    throw "ANSDMP.COM not found in $binDir"
}

$files = [System.Collections.Generic.List[object]]::new()

$comDest = Join-Path $outDir 'ANSDMP.COM'
Copy-Item -LiteralPath $com.FullName -Destination $comDest -Force
$files.Add([pscustomobject]@{
    name = 'ANSDMP.COM'
    source = $com.FullName
    size = (Get-Item -LiteralPath $comDest).Length
    sha256 = (Get-FileHash -LiteralPath $comDest -Algorithm SHA256).Hash
})

foreach ($name in @('msx2ansi.lib', 'msx2ansirom.lib')) {
    $source = Join-Path $libDir $name
    if (Test-Path -LiteralPath $source) {
        $dest = Join-Path $outDir $name
        Copy-Item -LiteralPath $source -Destination $dest -Force
        $files.Add([pscustomobject]@{
            name = $name
            source = $source
            size = (Get-Item -LiteralPath $dest).Length
            sha256 = (Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash
        })
    }
}

$manifest = [pscustomobject]@{
    label = $Label
    created = (Get-Date).ToString('s')
    repoRoot = $RepoRoot
    files = $files
}

$manifestPath = Join-Path $outDir 'build_manifest.json'
$manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $manifestPath -Encoding UTF8

Write-Host "Build snapshot saved to $outDir" -ForegroundColor Green
Write-Host "  ANSDMP.COM SHA-256: $(($files | Where-Object name -eq 'ANSDMP.COM').sha256)" -ForegroundColor Gray
