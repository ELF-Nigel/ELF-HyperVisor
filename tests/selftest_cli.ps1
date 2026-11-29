param(
    [Parameter(Mandatory = $true)][string]$ExePath,
    [string]$ExpectedBuild = ''
)
$ErrorActionPreference = 'Stop'
$tool = (Resolve-Path -LiteralPath $ExePath).Path
function Assert-Report($report, [string]$status, [int]$passed, [int]$skipped) {
    if ($report.schema_version -ne 1 -or $report.version -ne '0.1.0-alpha.2' -or
        $report.status -ne $status -or $report.passed -ne $passed -or
        $report.failed -ne 0 -or $report.skipped -ne $skipped -or
        $report.hardware_tested -ne $false -or $report.kernel_driver_built -ne $false -or
        $report.logical_processors -lt 1 -or $report.processor_groups -lt 1) {
        throw "unexpected self-test report: $($report | ConvertTo-Json -Compress -Depth 5)"
    }
    if ($ExpectedBuild -and $report.build_sha -ne $ExpectedBuild) { throw 'build revision mismatch' }
}

$json = & $tool --json
if ($LASTEXITCODE -ne 0) { throw 'software self-test failed' }
$report = $json | ConvertFrom-Json
Assert-Report $report 'passed' 8 0
if ($report.tests.Count -ne 8 -or ($report.tests | Where-Object { $_.passed -ne $true }) -or
    @($report.tests.name | Select-Object -Unique).Count -ne 8) { throw 'missing or duplicate test results' }

$text = & $tool
if ($LASTEXITCODE -ne 0 -or @($text | Where-Object { $_ -match '^\[pass\]' }).Count -ne 8) {
    throw 'text report missing individual test results'
}
foreach ($arguments in @(@('--json', '--hardware'), @('--hardware', '--json'))) {
    $output = & $tool @arguments
    if ($LASTEXITCODE -ne 2) { throw 'hardware mode must report unsupported' }
    $unsupported = $output | ConvertFrom-Json
    Assert-Report $unsupported 'unsupported' 0 8
    if ($unsupported.tests.Count -ne 0) { throw 'hardware mode must not claim software tests ran' }
}
foreach ($arguments in @(@('--json', '--invalid'), @('--json', '--json'))) {
    $output = & $tool @arguments
    if ($LASTEXITCODE -ne 2) { throw 'invalid arguments must return 2' }
    Assert-Report ($output | ConvertFrom-Json) 'invalid_args' 0 8
}
$helpText = & $tool --help
if ($LASTEXITCODE -ne 0 -or ($helpText -join ' ') -notmatch 'usage:') { throw 'help failed' }
Write-Output 'self-test cli checks passed'
