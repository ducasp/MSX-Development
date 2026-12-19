# Build SFTP client with SDCC 4.1.0 and the old Fusion-C ABI.
#
# This keeps the existing Fusion-C and ASMLIB libraries working. SDCC 4.5
# uses a new default ABI for its runtime; do not substitute it here without
# also replacing those libraries.

$ErrorActionPreference = 'Stop'

$SdccRoot  = 'C:\SDCC\4.1.0'
$Sdcc      = Join-Path $SdccRoot 'bin\sdcc.exe'
$Fusion    = 'C:\fusion-c\fusion-c'
$Hex2Bin   = 'C:\fusion-c\hex2bin.exe'
$SrcDir    = Join-Path $PSScriptRoot 'src'
$BuildDir  = Join-Path $env:TEMP 'opencode\sftp-410'
$ObjDir    = Join-Path $BuildDir 'obj'
$OutDir    = Join-Path $PSScriptRoot 'bin\Release'

foreach ($path in @($Sdcc, $Hex2Bin,
                    (Join-Path $Fusion 'include\crt0_msxdos_advanced.rel'),
                    (Join-Path $Fusion 'lib\fusion.lib'),
                    (Join-Path $Fusion 'lib\asm.lib')))
{
    if (-not (Test-Path -LiteralPath $path))
    {
        throw "Missing required file: $path"
    }
}

$version = & $Sdcc -v 2>&1 | Select-Object -First 1
if ($version -notmatch '4\.1\.0') {
    throw "Expected SDCC 4.1.0 at $Sdcc, got: $version"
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
        '--opt-code-size',
        '--allow-unsafe-read',
        '--code-loc', '0x180',
        '--data-loc', '0',
        '--disable-warning', '196',
        '-I', (Join-Path $SdccRoot 'include'),
        '-I', (Join-Path $Fusion 'header')
    )

    foreach ($name in @('print', 'screen0', 'popup', 'unapi_sftp', 'sftp'))
    {
        & $Sdcc @common -c (Join-Path $SrcDir "$name.c") -o (Join-Path $ObjDir "$name.rel")
        if ($LASTEXITCODE -ne 0) {
            throw "Compile failed: $name"
        }
    }

    Push-Location $BuildDir
    try
    {
        # SFTP uses its own decimal formatter and custom print(), so the
        # printf/sprintf _itoa/_ltoa helpers are not needed.
        $ihx = Join-Path $BuildDir 'sftp.ihx'
        & $Sdcc @common `
            --out-fmt-ihx --no-std-crt0 `
            -o $ihx `
            (Join-Path $Fusion 'include\crt0_msxdos_advanced.rel') `
            (Join-Path $Fusion 'lib\fusion.lib') `
            (Join-Path $Fusion 'lib\asm.lib') `
            (Join-Path $ObjDir 'print.rel') `
            (Join-Path $ObjDir 'screen0.rel') `
            (Join-Path $ObjDir 'popup.rel') `
            (Join-Path $ObjDir 'unapi_sftp.rel') `
            (Join-Path $ObjDir 'sftp.rel')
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

    $com = Join-Path $BuildDir 'sftp.com'
    Copy-Item -LiteralPath $com -Destination (Join-Path $OutDir 'sftp.com') -Force
    foreach ($ext in @('ihx', 'map', 'noi')) {
        $file = Join-Path $BuildDir "sftp.$ext"
        if (Test-Path -LiteralPath $file) {
            Copy-Item -LiteralPath $file -Destination (Join-Path $OutDir "sftp.$ext") -Force
        }
    }

    $hash = (Get-FileHash -LiteralPath $com -Algorithm SHA256).Hash
    Write-Host "Built $com"
    Write-Host "  Size:   $((Get-Item -LiteralPath $com).Length) bytes"
    Write-Host "  SHA256: $hash"
    Write-Host "Copied to $OutDir"
}
finally
{
    if ($createdLink) {
        cmd /c rmdir "$link" | Out-Null
    }
}
