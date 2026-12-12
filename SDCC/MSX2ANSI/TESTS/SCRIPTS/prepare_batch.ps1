[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('BASELINE', 'NEW', 'A', 'B', 'C', 'D', 'P')]
    [string]$Batch,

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
    $OutputRoot = Join-Path $RepoRoot 'SDCC\BIN'
}

$testsDir = Join-Path $RepoRoot 'SDCC\MSX2ANSI\TESTS'
$binDir = Join-Path $RepoRoot 'SDCC\ANSDMP\bin\Release'
$runDir = Join-Path $OutputRoot "$Batch-$Label"

New-Item -ItemType Directory -Path $runDir -Force | Out-Null

$allTests = @(Get-ChildItem -LiteralPath $testsDir -Filter '*.ANS' -File |
    Sort-Object Name |
    ForEach-Object { $_.BaseName })

$batchTests = @{
    'BASELINE' = $allTests
    'NEW' = @('T09BRFG', 'T09BRBG', 'T13CURS', 'T07RVS', 'T14STR')
    'A' = @(
        'T01COLOR',
        'T07SGR',
        'T08FEXT',
        'T11CTRL',
        'T09BRFG',
        'T09BRBG',
        'T13CURS',
        'T14STR'
    )
    'B' = @(
        'T01COLOR',
        'T07SGR',
        'T07RVS',
        'T09BRFG',
        'T09BRBG',
        'T13CURS',
        'T14STR'
    )
    'C' = @(
        'T01COLOR',
        'T07SGR',
        'T03BDL0',
        'T04AIL',
        'T04BDL',
        'T04CILOV',
        'T04DDLOV',
        'T05EDIT',
        'T05BIG',
        'T06BED0',
        'T06CED1',
        'T06DED2',
        'T06EINV',
        'T11LOW',
        'T11FF',
        'T12WRAP',
        'T15CURON'
    )
    'D' = @(
        'T25UL',
        'T26STRK',
        'T27DECOR',
        'T28DSCRL',
        'T29DEDIT',
        'T30DBLNK',
        'P06UL',
        'P07ULBLK'
    )
    'P' = @('P01ART', 'P02SCRL', 'P03CMD', 'P04ART', 'P05BLINK', 'P06UL', 'P07ULBLK')
}

$requested = @($batchTests[$Batch])
$missing = @($requested | Where-Object { -not (Test-Path -LiteralPath (Join-Path $testsDir "$_.ANS")) })
$selected = @($requested | Where-Object { Test-Path -LiteralPath (Join-Path $testsDir "$_.ANS") })

if ($selected.Count -eq 0) {
    throw "No test files found for batch $Batch in $testsDir"
}

$com = Get-ChildItem -LiteralPath $binDir -Filter 'ANSDMP.COM' -File -ErrorAction SilentlyContinue |
    Select-Object -First 1
if (-not $com) {
    throw "ANSDMP.COM not found in $binDir"
}

$comDest = Join-Path $runDir 'ANSDMP.COM'
Copy-Item -LiteralPath $com.FullName -Destination $comDest -Force
$comHash = (Get-FileHash -LiteralPath $comDest -Algorithm SHA256).Hash

foreach ($test in $selected) {
    Copy-Item -LiteralPath (Join-Path $testsDir "$test.ANS") -Destination $runDir -Force
}

$resultsPath = Join-Path $runDir 'results.csv'
if (-not (Test-Path -LiteralPath $resultsPath)) {
    $rows = @('Test,Status,Ticks,Notes,Screenshot')
    foreach ($test in $selected) {
        $rows += "$test,,,," 
    }
    $rows | Set-Content -LiteralPath $resultsPath -Encoding ASCII
}

$lines = [System.Collections.Generic.List[string]]::new()
$lines.Add("# Batch $Batch - $Label")
$lines.Add('')
$lines.Add("Generated: $((Get-Date).ToString('s'))")
$lines.Add("ANSDMP.COM SHA-256: $comHash")
$lines.Add('')
$lines.Add('Copy the **contents** of this folder to the MSX test directory. Use `A:\TESTS` for the regression batches and `A:\DBGTST` only for ad-hoc files. Run each test from the MSX-DOS prompt:')
$lines.Add('')
$lines.Add('```text')
$lines.Add('CD TESTS')
$lines.Add('ANSDMP <TEST>.ANS')
$lines.Add('```')
$lines.Add('')
$lines.Add('ANSDMP stays in SCREEN 7 until you press a key. Press the key after judging the result; it then prints the tick count and returns to DOS.')
$lines.Add('')
$lines.Add('| Test | PASS/FAIL | Ticks | Notes |')
$lines.Add('| --- | --- | --- | --- |')
foreach ($test in $selected) {
    $lines.Add("| ``$test`` |  |  |  |")
}
$lines.Add('')
$lines.Add('Record results in `results.csv` (or report PASS/FAIL and ticks directly). For a failure or an unexpected colour/wrap result, capture only that test screen.')
$lines.Add('')
if ($Batch -eq 'BASELINE') {
    $lines.Add('Notes:')
    $lines.Add('- `T06DED2` (ED2 homes), `T11FF` (FF clears/homes) and `T11LOW` (CP437-only) are intentional/format-specific differences.')
    $lines.Add('- `T12WRAP` documents the intentional immediate-wrap behaviour at column 80; keep that baseline.')
    $lines.Add('- `T08B16` checks that a long SGR does not disable the cursor-position callback; the callback itself needs the TELNET test.')
    $lines.Add('- `P01ART`, `P02SCRL`, `P03CMD` and `P04ART` are performance baselines; record their ticks if included.')
}
if ($Batch -eq 'NEW') {
    $lines.Add('')
    $lines.Add('Expected current-build (before) results:')
    $lines.Add('- `T09BRFG`: codes 90-97 ignored; all swatches look default.')
    $lines.Add('- `T09BRBG`: codes 100-107 ignored; blocks stay black and row 7 is not red.')
    $lines.Add('- `T13CURS`: private mode ignored; cursor sprite remains visible.')
    $lines.Add('- `T07RVS`: stored-colour swap makes some swatches wrong.')
    $lines.Add('- `T14STR`: OSC/DCS/APC/PM payload text is printed.')
}
if ($Batch -eq 'A') {
    $lines.Add('')
    $lines.Add('Expected after Batch A:')
    $lines.Add('- `T09BRFG`: 90-97 show distinct bright foreground colours.')
    $lines.Add('- `T09BRBG`: 100-107 show bright backgrounds; row 7 is a red band.')
    $lines.Add('- `T13CURS`: no cursor sprite at the end.')
    $lines.Add('- `T14STR`: no SHOULD_NOT_PRINT payload text.')
    $lines.Add('- `T01COLOR`, `T07SGR`, `T08FEXT`, `T11CTRL`: unchanged/PASS.')
    $lines.Add('- `T07RVS` is Batch B, not included here.')
}
if ($Batch -eq 'B') {
    $lines.Add('')
    $lines.Add('Expected after Batch B:')
    $lines.Add('- `T07RVS`: all four swatches match BLACK/RED, BLACK/RED, BLUE/WHITE, RED/BLACK.')
    $lines.Add('- `T01COLOR` and `T07SGR`: unchanged/PASS.')
    $lines.Add('- `T09BRFG`, `T09BRBG`, `T13CURS`, `T14STR`: Batch A still PASS.')
}
if ($Batch -eq 'C') {
    $lines.Add('')
    $lines.Add('Expected current build:')
    $lines.Add('- `T01COLOR` / `T07SGR`: the SGR 0 swatch is now bold yellow on blue; reverse blocks are black on white.')
    $lines.Add('- `T03BDL0` and `T05BIG`: corrected expectation text; both should PASS.')
    $lines.Add('- `T04*`, `T05EDIT`, `T06B`-`T06E`, `T11LOW`, `T11FF`, `T12*`: unchanged from the validated baseline.')
    $lines.Add('- `T06DED2`, `T11FF`, `T11LOW`: intentional/format-specific differences; judge against the on-screen text.')
    $lines.Add('- `T15CURON`: cursor must be absent during the 200 blink lines and visible again after the clear.')
}
if ($Batch -eq 'D') {
    $lines.Add('')
    $lines.Add('Expected decoration build:')
    $lines.Add('- `T25UL` / `T26STRK`: underline on font row 8 and strike on row 5, including spaces; SGR 24/29 clear them.')
    $lines.Add('- `T27DECOR`: SGR 21 draws two lines on rows 6 and 8; SGR 0 clears all decorations.')
    $lines.Add('- `T28DSCRL` / `T29DEDIT`: decorations move and erase with the glyphs.')
    $lines.Add('- `T30DBLNK`: decoration blinks with the glyph; the blink-off page shows no line or text.')
    $lines.Add('- `P06UL` / `P07ULBLK`: record ticks and compare with `P04ART` / `P05BLINK`.')
}
if ($Batch -eq 'P') {
    $lines.Add('')
    $lines.Add('Record the VDP ticks printed after each run:')
    $lines.Add('- `P01ART`, `P02SCRL`, `P03CMD`, `P04ART`, `P05BLINK`.')
    $lines.Add('- `P05BLINK` is the same art workload as `P04ART` with every line blinking.')
    $lines.Add('- `P06UL` and `P07ULBLK` are the decorated forms of `P04ART` and `P05BLINK`.')
    $lines.Add('- Include CPU speed and video standard (PAL/NTSC) in the notes.')
}
if ($missing.Count -gt 0) {
    $lines.Add('')
    $lines.Add("Not present yet in this batch: $($missing -join ', '). They will be included when the files exist.")
}

$lines -join "`r`n" | Set-Content -LiteralPath (Join-Path $runDir 'RUN.md') -Encoding UTF8

Write-Host "Batch $Batch ($Label) prepared in $runDir" -ForegroundColor Green
Write-Host "  tests: $($selected.Count)" -ForegroundColor Gray
Write-Host "  ANSDMP.COM SHA-256: $comHash" -ForegroundColor Gray
if ($missing.Count -gt 0) {
    Write-Host "  not present yet: $($missing -join ', ')" -ForegroundColor Yellow
}
