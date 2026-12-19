param(
    [Parameter(Mandatory)][string]$Apps,
    [Parameter(Mandatory)][string]$Probe,
    [Parameter(Mandatory)][string]$Results,
    [ValidateRange(1, 15)][int]$Rounds = 5,
    [ValidateSet('Gran','Widgets','Quick','Electron','Wpf')]
    [string[]]$CasesToRun = @('Gran','Widgets','Quick','Electron','Wpf')
)
$ErrorActionPreference = 'Stop'
$probePath = (Resolve-Path -LiteralPath $Probe).Path
$names = @('Gran', 'Widgets', 'Quick', 'Electron', 'Wpf')
$titles = @('Gran UI', 'Qt Widgets', 'Qt Quick', 'Electron', 'WPF')
$cases = foreach ($i in 0..4) {
    if ($names[$i] -notin $CasesToRun) { continue }
    $root = (Resolve-Path -LiteralPath (Join-Path $Apps $names[$i])).Path
    $appsFound = @(Get-ChildItem -LiteralPath $root -Filter '*.exe' -File |
        Where-Object { $_.BaseName -notmatch '^(vc_redist|d3dcompiler|createdump|QtWebEngineProcess)' })
    if ($appsFound.Count -ne 1) { throw "Expected one application in $root, got $($appsFound.Name -join ', ')" }
    $bytes = (Get-ChildItem -LiteralPath $root -File -Recurse | Measure-Object Length -Sum).Sum
    [pscustomobject]@{ Name=$names[$i]; Path=$appsFound[0].FullName; Bytes=[long]$bytes
        Title=($titles[$i] + ' compact benchmark') }
}
if (Test-Path -LiteralPath $Results) { throw "Choose a new results file: $Results" }
for ($round = 0; $round -le $Rounds; $round++) {
    for ($i = 0; $i -lt $cases.Count; $i++) {
        $case = $cases[($i + [Math]::Max(0, $round - 1)) % $cases.Count]
        $json = & $probePath $case.Path $case.Title
        if ($LASTEXITCODE -ne 0) { throw "Probe failed for $($case.Name), round $round" }
        $records = @($json | Where-Object { $_ -match '^\{"startupMs":' })
        if ($records.Count -ne 1) { throw "Probe returned no unique measurement for $($case.Name): $json" }
        $sample = $records[0] | ConvertFrom-Json
        $sample | Add-Member NoteProperty name $case.Name
        $sample | Add-Member NoteProperty round $round
        $sample | Add-Member NoteProperty payloadBytes $case.Bytes
        $sample | ConvertTo-Json -Compress | Add-Content -LiteralPath $Results -Encoding utf8
        Write-Output "$($case.Name) round $round, visible changes $($sample.visibleChanges)"
        Start-Sleep -Milliseconds 500
    }
}
