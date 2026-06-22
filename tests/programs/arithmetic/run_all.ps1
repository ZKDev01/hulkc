$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootDir = Resolve-Path "$scriptDir\..\..\.."
$hulkc = Join-Path $rootDir "build\hulk.exe"
Set-Location $scriptDir

Get-ChildItem -Filter *.hulk | ForEach-Object {
    Write-Host "`n=== File: $($_.Name) ==="
    & $hulkc $_.Name --run
    Write-Host ""
}
