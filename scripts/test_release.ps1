param(
    [string]$Root = $PSScriptRoot,
    [string]$ReportPath = ''
)
$ErrorActionPreference = 'Stop'
$packageRoot = (Resolve-Path -LiteralPath $Root).Path
$manifest = Get-Content -Raw -LiteralPath (Join-Path $packageRoot 'build-info.json') | ConvertFrom-Json
foreach ($name in @('runtime_tests.exe', 'exit_tests_release.exe', 'exit_tests_debug.exe')) {
    $path = Join-Path $packageRoot "tests\$name"
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "missing test: $name" }
    & $path
    if ($LASTEXITCODE -ne 0) { throw "test failed: $name" }
}
$output = & (Join-Path $packageRoot 'hvselftest.exe') --json
if ($LASTEXITCODE -ne 0) { throw 'software self-test failed' }
$report = $output | ConvertFrom-Json
if ($report.status -ne 'passed' -or $report.passed -ne 8 -or $report.failed -ne 0 -or
    $report.hardware_tested -ne $false -or $report.build_sha -ne $manifest.commit_sha -or
    $report.version -ne $manifest.version) { throw 'self-test report or build identity mismatch' }
if ($ReportPath) { $output | Set-Content -LiteralPath $ReportPath -Encoding utf8 }
Write-Output "all packaged software tests passed; build $($report.build_sha)"
Write-Output 'hardware and kernel driver behavior remain unverified'
