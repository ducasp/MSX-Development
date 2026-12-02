# Build TELNET with SDCC 4.1.0 (old calling convention), side by side with 4.5.
#
# Prerequisites:
# - SDCC 4.1.0 extracted to C:\SDCC\4.1.0
# - Fusion-C at C:\fusion-c\fusion-c
# - The 4.1.0 z80.lib cleaned as described in BUILDINSTRUCTIONS.MD:
#     remove printf_large.rel, sprintf.rel, vprintf.rel
# - The modified old-ABI helper library at:
#     C:\fusion-c\Tools\_SDCC modified original lib\Windows\z80.lib

$ErrorActionPreference = 'Stop'

$SdccRoot   = 'C:\SDCC\4.1.0'
$Sdcc       = Join-Path $SdccRoot 'bin\sdcc.exe'
$Sdar       = Join-Path $SdccRoot 'bin\sdar.exe'
$Fusion     = 'C:\fusion-c\fusion-c'
$Modified   = 'C:\fusion-c\Tools\_SDCC modified original lib\Windows\z80.lib'
$Hex2Bin    = 'C:\fusion-c\hex2bin.exe'
$SrcDir     = Join-Path $PSScriptRoot 'src'
$BuildDir   = Join-Path $env:TEMP 'opencode\telnet-410'
$ObjDir     = Join-Path $BuildDir 'obj'

foreach ($path in @($Sdcc, $Sdar, $Modified, $Hex2Bin,
                    (Join-Path $Fusion 'include\crt0_msxdos_advanced.rel'),
                    (Join-Path $Fusion 'lib\fusion.lib'),
                    (Join-Path $Fusion 'lib\asm.lib'),
                    (Join-Path $Fusion 'lib\msx2ansi.lib')))
{
    if (-not (Test-Path -LiteralPath $path)) {
        throw "Missing required file: $path"
    }
}

$version = & $Sdcc -v 2>&1 | Select-Object -First 1
if ($version -notmatch '4\.1\.0') {
    throw "Expected SDCC 4.1.0 at $Sdcc, got: $version"
}

$z80lib = Join-Path $SdccRoot 'lib\z80\z80.lib'
$stockPrintf = & $Sdar -t $z80lib | Select-String -Pattern 'printf_large|sprintf|vprintf'
if ($stockPrintf) {
    Write-Warning "The 4.1.0 z80.lib still contains stock printf modules. Remove them as described in BUILDINSTRUCTIONS.MD; otherwise Fusion-C's MSX-compatible printf/sprintf may not be used."
}

New-Item -ItemType Directory -Force -Path $ObjDir | Out-Null

# The sources use ../../fusion-c/header, so a temporary junction is needed
# when building from the repository.
$link = Join-Path (Split-Path $PSScriptRoot -Parent) 'fusion-c'
$createdLink = $false
if (-not (Test-Path -LiteralPath $link)) {
    New-Item -ItemType Junction -Path $link -Target $Fusion | Out-Null
    $createdLink = $true
}

try
{
    $inc = Join-Path $SdccRoot 'include'
    $finc = Join-Path $Fusion 'header'

    foreach ($name in @('print', 'Telnet', 'UnapiHelper', 'XYMODEM'))
    {
        & $Sdcc -mz80 --opt-code-speed --allow-unsafe-read `
            --code-loc 0x180 --data-loc 0 --disable-warning 196 `
            -I $inc -I $finc -c (Join-Path $SrcDir "$name.c") `
            -o (Join-Path $ObjDir "$name.rel")
        if ($LASTEXITCODE -ne 0) {
            throw "Compile failed: $name"
        }
    }

    Push-Location $BuildDir
    try
    {
        & $Sdar -x $Modified _itoa.rel _ltoa.rel
        if ($LASTEXITCODE -ne 0) {
            throw 'Failed to extract _itoa.rel/_ltoa.rel from the modified z80.lib'
        }

        $ihx = Join-Path $BuildDir 'TELNET.ihx'
        if (Test-Path -LiteralPath $ihx) {
            Remove-Item -LiteralPath $ihx -Force
        }

        & $Sdcc -mz80 --out-fmt-ihx --no-std-crt0 `
            --code-loc 0x180 --data-loc 0 --disable-warning 196 `
            --allow-unsafe-read -o $ihx `
            (Join-Path $Fusion 'include\crt0_msxdos_advanced.rel') `
            (Join-Path $Fusion 'lib\msx2ansi.lib') `
            (Join-Path $Fusion 'lib\fusion.lib') `
            (Join-Path $Fusion 'lib\asm.lib') `
            (Join-Path $ObjDir 'print.rel') `
            (Join-Path $ObjDir 'Telnet.rel') `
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

    $com = Join-Path $BuildDir 'TELNET.COM'
    $hash = (Get-FileHash -LiteralPath $com -Algorithm SHA256).Hash
    Write-Host "Built $com"
    Write-Host "  Size:   $((Get-Item -LiteralPath $com).Length) bytes"
    Write-Host "  SHA256: $hash"
}
finally
{
    if ($createdLink) {
        cmd /c rmdir "$link" | Out-Null
    }
}
