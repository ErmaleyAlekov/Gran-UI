param(
    [Parameter(Mandatory)][string]$Executable,
    [Parameter(Mandatory)][ValidateSet('d3d11','d3d12')][string]$Backend,
    [Parameter(Mandatory)][ValidateRange(16,86400)][int]$Seconds,
    [Parameter(Mandatory)][ValidateRange(1,65536)][int]$GrowthLimitMiB,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$binary = (Resolve-Path -LiteralPath $Executable).Path
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$directory = New-Item -ItemType Directory -Path $OutputDirectory
$process = Start-Process -FilePath $binary -WorkingDirectory $root -PassThru -NoNewWindow `
    -ArgumentList $Backend,$Seconds,$GrowthLimitMiB `
    -RedirectStandardOutput (Join-Path $directory.FullName 'memory.csv') `
    -RedirectStandardError (Join-Path $directory.FullName 'adapter.log')
try {
    # Сохраняем дескриптор до выхода для получения кода процесса в Windows PowerShell 5.1.
    # Open the process handle before exit to retain its exit code in Windows PowerShell 5.1.
    [void]$process.Handle
    if (!$process.WaitForExit(($Seconds + 45) * 1000)) { throw 'GPU run timed out' }
    if ($null -eq $process.ExitCode) { throw 'Cannot read the GPU process exit code' }
    if ($process.ExitCode -ne 0) {
        throw (Get-Content -LiteralPath (Join-Path $directory.FullName 'adapter.log') -Raw)
    }
} finally {
    if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }
    $process.Dispose()
}
