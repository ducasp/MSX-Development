[CmdletBinding()]
param(
    [string]$TestsDir = (Join-Path $PSScriptRoot '..'),
    [int]$ExpectedCount = 0
)

$ErrorActionPreference = 'Stop'

$testsDir = (Resolve-Path -LiteralPath $TestsDir).Path
$files = @(Get-ChildItem -LiteralPath $testsDir -Filter '*.ANS' -File | Sort-Object Name)
$issues = [System.Collections.Generic.List[string]]::new()

if ($files.Count -eq 0) {
    $issues.Add('No .ANS files found.')
}

foreach ($file in $files) {
    if ($file.BaseName.Length -gt 8) {
        $issues.Add("8.3 name too long: $($file.Name) (base $($file.BaseName.Length), max 8)")
    }

    $ext = $file.Extension.TrimStart('.')
    if ($ext.Length -gt 3) {
        $issues.Add("8.3 extension too long: $($file.Name) (extension $($ext.Length), max 3)")
    }

    $bytes = [System.IO.File]::ReadAllBytes($file.FullName)
    if ($bytes.Length -eq 0) {
        $issues.Add("Empty file: $($file.Name)")
    }

    for ($i = 0; $i -lt $bytes.Length; $i++) {
        if ($bytes[$i] -eq 0) {
            $issues.Add("NUL byte at offset ${i}: $($file.Name)")
            break
        }
    }
}

if ($ExpectedCount -gt 0 -and $files.Count -ne $ExpectedCount) {
    $issues.Add("Expected $ExpectedCount .ANS files, found $($files.Count).")
}

if ($issues.Count -gt 0) {
    Write-Host "ANS validation FAILED:" -ForegroundColor Red
    foreach ($issue in $issues) {
        Write-Host "  - $issue" -ForegroundColor Red
    }
    exit 1
}

Write-Host "ANS validation OK: $($files.Count) files, 8.3 names, no NUL bytes." -ForegroundColor Green
