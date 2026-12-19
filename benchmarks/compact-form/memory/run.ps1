param(
    [Parameter(Mandatory)][string]$Bin,
    [Parameter(Mandatory)][string]$Results,
    [ValidateRange(1,15)][int]$Rounds = 5
)
$ErrorActionPreference = 'Stop'
$binDir = (Resolve-Path -LiteralPath $Bin).Path
if (Test-Path -LiteralPath $Results) { throw "Choose a new results directory" }
$outDir = (New-Item -ItemType Directory -Path $Results).FullName
$cases = @(
    @{Name='native'; Exe='MiniD3D12.exe'; Args=@(); Title='D3D12 memory benchmark'},
    @{Name='empty'; Exe='Gran.exe'; Args=@('--empty'); Title='Gran UI empty benchmark'},
    @{Name='form'; Exe='Gran.exe'; Args=@(); Title='Gran UI compact benchmark'}
)
$previousAdapter = $env:GRAN_ADAPTER
try {
    $env:GRAN_ADAPTER = 'AMD'
    for ($round = 0; $round -le $Rounds; ++$round) {
        for ($i = 0; $i -lt $cases.Length; ++$i) {
            $case = $cases[($i + [Math]::Max(0, $round - 1)) % $cases.Length]
            $prefix = Join-Path $outDir "$round-$($case.Name)"
            $start = @{FilePath=(Join-Path $binDir $case.Exe); WorkingDirectory=$binDir; PassThru=$true;
                RedirectStandardOutput="$prefix.stdout"; RedirectStandardError="$prefix.stderr"}
            if ($case.Args.Count) { $start.ArgumentList = $case.Args }
            $proc = Start-Process @start
            try {
                $wait = [Diagnostics.Stopwatch]::StartNew()
                do {
                    Start-Sleep -Milliseconds 20
                    $proc.Refresh()
                    if ($proc.HasExited -or $wait.Elapsed.TotalSeconds -gt 25) {
                        throw "No benchmark window for $prefix; see stderr"
                    }
                } until ($proc.MainWindowTitle -eq $case.Title)
                Start-Sleep -Milliseconds 2000
                $data = & (Join-Path $binDir 'Snapshot.exe') $proc.Id
                if ($LASTEXITCODE -ne 0) { throw "Memory snapshot failed" }
                $data | Set-Content -LiteralPath "$prefix.pages.csv"
                $target = $proc.Id
                $gpu = @(Get-CimInstance -ClassName Win32_PerfRawData_GPUPerformanceCounters_GPUProcessMemory -Filter "Name LIKE 'pid_${target}_%'" |
                    Where-Object { $_.Name -match "^pid_${target}_" })
                if ($gpu.Count -eq 0) { throw "WDDM counters unavailable for PID $target" }
                $gpu | Select-Object Name,DedicatedUsage,SharedUsage,TotalCommitted |
                    Export-Csv -LiteralPath "$prefix.gpu.csv" -NoTypeInformation
                Write-Output "$round $($case.Name) $($data[0])"
            } finally {
                if (!$proc.HasExited) {
                    [void]$proc.CloseMainWindow()
                    if (!$proc.WaitForExit(5000)) { $proc.Kill($true); $proc.WaitForExit() }
                }
                $proc.Dispose()
            }
        }
    }
} finally { $env:GRAN_ADAPTER = $previousAdapter }
