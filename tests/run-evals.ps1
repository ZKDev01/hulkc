param(
    [string]$Filter = "*",
    [switch]$Verbose,
    [switch]$UpdateExpected,
    [switch]$PassThru
)

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootDir = Resolve-Path "$scriptDir\.."
$hulkc = Join-Path $rootDir "hulk.exe"
if (!(Test-Path -LiteralPath $hulkc)) {
    $hulkc = Join-Path $rootDir "build\hulk.exe"
}
$evalsDir = Join-Path $scriptDir "evals"

if (!(Test-Path -LiteralPath $hulkc)) {
    Write-Host "ERROR: No se encuentra hulkc.exe en $hulkc" -ForegroundColor Red
    exit 1
}

$okTests = @()
$errorTests = @()

Get-ChildItem -LiteralPath (Join-Path $evalsDir "ok") -Recurse -Filter *.hulk | ForEach-Object {
    $expectedFile = [System.IO.Path]::ChangeExtension($_.FullName, ".expected")
    if (Test-Path -LiteralPath $expectedFile) {
        $okTests += @{
            File = $_.FullName
            Name = $_.FullName.Substring($evalsDir.Length + 1)
            ExpectedFile = $expectedFile
            Category = "ok"
        }
    }
}

Get-ChildItem -LiteralPath (Join-Path $evalsDir "errors") -Recurse -Filter *.hulk | ForEach-Object {
    $exitFile = [System.IO.Path]::ChangeExtension($_.FullName, ".exit")
    if (Test-Path -LiteralPath $exitFile) {
        $errorTests += @{
            File = $_.FullName
            Name = $_.FullName.Substring($evalsDir.Length + 1)
            ExitFile = $exitFile
            Category = "error"
        }
    }
}

if ($Filter -eq "*") {
    $filteredOk = $okTests
    $filteredErrors = $errorTests
} else {
    $pattern = $Filter -replace '\\', '\\' -replace '/', '\\' -replace '\*', '.*'
    $filteredOk = $okTests | Where-Object { $_.Name -match $pattern }
    $filteredErrors = $errorTests | Where-Object { $_.Name -match $pattern }
}

$total = $filteredOk.Count + $filteredErrors.Count
$passed = 0
$failed = 0
$failures = @()

function Run-Test([string]$arguments) {
    $pinfo = New-Object System.Diagnostics.ProcessStartInfo
    $pinfo.FileName = $hulkc
    $pinfo.Arguments = $arguments
    $pinfo.RedirectStandardOutput = $true
    $pinfo.RedirectStandardError = $true
    $pinfo.UseShellExecute = $false
    $pinfo.CreateNoWindow = $true

    $p = New-Object System.Diagnostics.Process
    $p.StartInfo = $pinfo
    $p.Start() | Out-Null
    $stdout = $p.StandardOutput.ReadToEnd()
    $stderr = $p.StandardError.ReadToEnd()
    $p.WaitForExit()
    return @{
        ExitCode = $p.ExitCode
        Stdout = $stdout
        Stderr = $stderr
    }
}

function Normalize-Output($text) {
    $text = $text -replace "`r`n", "`n"
    $text = $text -replace "`r", "`n"
    return $text.TrimEnd()
}

function Write-Fail($name, $detail) {
    Write-Host "  FAIL" -ForegroundColor Red -NoNewline
    Write-Host "  $name"
    if ($Verbose) {
        Write-Host "       $detail" -ForegroundColor DarkGray
    }
}

function Write-Pass($name) {
    Write-Host "  PASS" -ForegroundColor Green -NoNewline
    Write-Host "  $name"
}

Write-Host "`n=== HULK Eval Runner ===" -ForegroundColor Cyan
if ($filteredOk.Count -gt 0) {
    Write-Host "`n--- OK tests ($($filteredOk.Count)) ---" -ForegroundColor Yellow
    foreach ($test in $filteredOk) {
        $result = Run-Test "`"$($test.File)`" --run"

        $expectedContent = Get-Content -LiteralPath $test.ExpectedFile -Raw
        $expectedNormalized = Normalize-Output($expectedContent)
        $actualNormalized = Normalize-Output($result.Stdout)

        if ($result.ExitCode -eq 0 -and $actualNormalized -eq $expectedNormalized) {
            Write-Pass $test.Name
            $passed++
        } else {
            Write-Fail $test.Name ""
            $failures += @{
                Name = $test.Name
                Category = "ok"
                ExitCode = $result.ExitCode
                ExpectedExitCode = 0
                Expected = $expectedNormalized
                Actual = $actualNormalized
                Stderr = $result.Stderr
            }
            $failed++
            if ($Verbose) {
                if ($result.ExitCode -ne 0) {
                    Write-Host "         Exit code: $($result.ExitCode) (expected 0)" -ForegroundColor Red
                    if ($result.Stderr) {
                        Write-Host "         stderr: $($result.Stderr)" -ForegroundColor Red
                    }
                }
                if ($actualNormalized -ne $expectedNormalized) {
                    Write-Host "         --- expected ---" -ForegroundColor DarkGray
                    Write-Host $expectedNormalized -ForegroundColor DarkGray
                    Write-Host "         --- actual ---" -ForegroundColor DarkGray
                    Write-Host $actualNormalized -ForegroundColor DarkGray
                    Write-Host "         ---" -ForegroundColor DarkGray
                }
            }
        }
    }
}

if ($filteredErrors.Count -gt 0) {
    Write-Host "`n--- Error tests ($($filteredErrors.Count)) ---" -ForegroundColor Yellow
    foreach ($test in $filteredErrors) {
        $result = Run-Test "`"$($test.File)`" --run"

        $expectedExitCode = [int](Get-Content -LiteralPath $test.ExitFile -Raw).Trim()
        $stderrNormalized = Normalize-Output($result.Stderr)

        if ($result.ExitCode -eq $expectedExitCode) {
            Write-Pass $test.Name
            $passed++
        } else {
            Write-Fail $test.Name ""
            $failures += @{
                Name = $test.Name
                Category = "error"
                ExitCode = $result.ExitCode
                ExpectedExitCode = $expectedExitCode
                Expected = $expectedExitCode
                Actual = $result.ExitCode
                Stderr = $result.Stderr
            }
            $failed++
            if ($Verbose) {
                Write-Host "         Exit code: $($result.ExitCode) (expected $expectedExitCode)" -ForegroundColor Red
                if ($stderrNormalized) {
                    Write-Host "         stderr: $stderrNormalized" -ForegroundColor Red
                }
            }
        }
    }
}

Write-Host ""
Write-Host "=== Resumen ===" -ForegroundColor Cyan
Write-Host "  Total : $total" -ForegroundColor White
Write-Host "  PASS  : $passed" -ForegroundColor Green
if ($failed -gt 0) {
    Write-Host "  FAIL  : $failed" -ForegroundColor Red
}

if ($failures.Count -gt 0) {
    Write-Host "`nFallos:" -ForegroundColor Red
    foreach ($f in $failures) {
        Write-Host "  [$($f.Category)] $($f.Name)" -ForegroundColor Red
        Write-Host "         exit: $($f.ExitCode) (expected $($f.ExpectedExitCode))" -ForegroundColor DarkGray
        if ($f.Category -eq "ok" -and $f.Expected -ne $f.Actual) {
            Write-Host "         diff (expected vs actual):" -ForegroundColor DarkGray
            $expectedLines = $f.Expected -split "`n"
            $actualLines = $f.Actual -split "`n"
            for ($i = 0; $i -lt [Math]::Max($expectedLines.Count, $actualLines.Count); $i++) {
                $e = if ($i -lt $expectedLines.Count) { $expectedLines[$i] } else { "" }
                $a = if ($i -lt $actualLines.Count) { $actualLines[$i] } else { "" }
                if ($e -ne $a) {
                    Write-Host "         -[$i]: |$e|" -ForegroundColor Red
                    Write-Host "         +[$i]: |$a|" -ForegroundColor Green
                }
            }
        }
    }
}

if ($PassThru) {
    return @{
        Total = $total
        Passed = $passed
        Failed = $failed
        Failures = $failures
    }
}

if ($failed -gt 0) { exit 1 } else { exit 0 }
