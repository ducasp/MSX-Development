# Build SSH with SDCC 4.1.0 and the old Fusion-C ABI.
#
# This keeps the existing Fusion-C, ASMLIB and MSX2ANSI libraries working.
# SDCC 4.5 uses a new default ABI for its runtime; do not substitute it here
# without also replacing those libraries.

$ErrorActionPreference = 'Stop'

$SdccRoot  = 'C:\SDCC\4.1.0'
$Sdcc      = Join-Path $SdccRoot 'bin\sdcc.exe'
$Sdar      = Join-Path $SdccRoot 'bin\sdar.exe'
$Fusion    = 'C:\fusion-c\fusion-c'
$Modified  = 'C:\fusion-c\Tools\_SDCC modified original lib\Windows\z80.lib'
$Hex2Bin   = 'C:\fusion-c\hex2bin.exe'
$SrcDir    = Join-Path $PSScriptRoot 'src'
$BuildDir  = Join-Path $env:TEMP 'opencode\ssh-410'
$ObjDir    = Join-Path $BuildDir 'obj'
$OutDir    = Join-Path $PSScriptRoot 'bin\Release'

foreach ($path in @($Sdcc, $Sdar, $Modified, $Hex2Bin,
                    (Join-Path $Fusion 'include\crt0_msxdos_advanced.rel'),
                    (Join-Path $Fusion 'lib\fusion.lib'),
                    (Join-Path $Fusion 'lib\asm.lib'),
                    (Join-Path $Fusion 'lib\msx2ansi.lib'),
                    (Join-Path $Fusion 'header\msx2ansi.h')))
{
    if (-not (Test-Path -LiteralPath $path)) {
        throw "Missing required file: $path"
    }
}

$version = & $Sdcc -v 2>&1 | Select-Object -First 1
if ($version -notmatch '4\.1\.0') {
    throw "Expected SDCC 4.1.0 at $Sdcc, got: $version"
}

if (-not (Select-String -Path (Join-Path $Fusion 'header\msx2ansi.h') -Pattern 'EnableBlink' -Quiet)) {
    throw 'The Fusion-C msx2ansi.h is too old. Copy SDCC\MSX2ANSI\msx2ansi.h into Fusion-C first.'
}

# The source includes ../../fusion-c/header. When building from the repository,
# that resolves to UNAPI/fusion-c.
$link = Join-Path (Split-Path $PSScriptRoot -Parent) 'fusion-c'
$createdLink = $false
if (-not (Test-Path -LiteralPath $link)) {
    New-Item -ItemType Junction -Path $link -Target $Fusion | Out-Null
    $createdLink = $true
}

try
{
    if (Test-Path -LiteralPath $BuildDir) {
        Remove-Item -LiteralPath $BuildDir -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $ObjDir, $OutDir | Out-Null

    $common = @(
        '-mz80',
        '--opt-code-speed',
        '--allow-unsafe-read',
        '--code-loc', '0x180',
        '--data-loc', '0',
        '--disable-warning', '196',
        '-I', (Join-Path $SdccRoot 'include'),
        '-I', (Join-Path $Fusion 'header')
    )

    foreach ($name in @('print', 'ssh', 'UnapiHelper', 'XYMODEM'))
    {
        & $Sdcc @common -c (Join-Path $SrcDir "$name.c") -o (Join-Path $ObjDir "$name.rel")
        if ($LASTEXITCODE -ne 0) {
            throw "Compile failed: $name"
        }
    }

    Push-Location $BuildDir
    try
    {
        # Fusion-C's printf/sprintf expects the old-ABI _itoa/_ltoa helpers.
        # SDCC 4.1.0's stock z80.lib names the replacements differently, so
        # take the two helpers from the modified library and link them last.
        & $Sdar -x $Modified _itoa.rel _ltoa.rel
        if ($LASTEXITCODE -ne 0) {
            throw 'Failed to extract _itoa.rel/_ltoa.rel from the modified z80.lib'
        }

        $ihx = Join-Path $BuildDir 'ssh.ihx'
        & $Sdcc @common `
            --out-fmt-ihx --no-std-crt0 `
            -o $ihx `
            (Join-Path $Fusion 'include\crt0_msxdos_advanced.rel') `
            (Join-Path $Fusion 'lib\msx2ansi.lib') `
            (Join-Path $Fusion 'lib\fusion.lib') `
            (Join-Path $Fusion 'lib\asm.lib') `
            (Join-Path $ObjDir 'print.rel') `
            (Join-Path $ObjDir 'ssh.rel') `
            (Join-Path $ObjDir 'UnapiHelper.rel') `
            (Join-Path $ObjDir 'XYMODEM.rel') `
            (Join-Path $BuildDir '_itoa.rel') `
            (Join-Path $BuildDir '_ltoa.rel')
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $ihx)) {
            throw 'Link failed'
        }
    }
    finally
    {
        Pop-Location
    }

    & $Hex2Bin -e com $ihx
    if ($LASTEXITCODE -ne 0) {
        throw 'hex2bin failed'
    }

    $com = Join-Path $BuildDir 'ssh.com'
    Copy-Item -LiteralPath $com -Destination (Join-Path $OutDir 'ssh.com') -Force
    foreach ($ext in @('ihx', 'map', 'noi')) {
        $file = Join-Path $BuildDir "ssh.$ext"
        if (Test-Path -LiteralPath $file) {
            Copy-Item -LiteralPath $file -Destination (Join-Path $OutDir "ssh.$ext") -Force
        }
    }

    $dsk = 'C:\fusion-c\dsk'
    if (Test-Path -LiteralPath $dsk) {
        Copy-Item -LiteralPath $com -Destination (Join-Path $dsk 'ssh.com') -Force
    }

    $hash = (Get-FileHash -LiteralPath $com -Algorithm SHA256).Hash
    Write-Host "Built $com"
    Write-Host "  Size:   $((Get-Item -LiteralPath $com).Length) bytes"
    Write-Host "  SHA256: $hash"
    Write-Host "Copied to $OutDir"
    if (Test-Path -LiteralPath $dsk) {
        Write-Host "Copied to $dsk"
    }
}
finally
{
    if ($createdLink) {
        cmd /c rmdir "$link" | Out-Null
    }
}
