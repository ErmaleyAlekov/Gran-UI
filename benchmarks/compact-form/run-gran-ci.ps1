#requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Beresta,
    [Parameter(Mandatory)][string]$OutputDirectory,
    [string]$Explanations = '{}',
    [string]$Summary
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$PSNativeCommandArgumentPassing = 'Standard'
$project = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$dependency = (Resolve-Path -LiteralPath $Beresta).Path
$baseline = Join-Path $PSScriptRoot 'windows-x64-2026-12-19.jsonl'
$expectedBeresta = '82d773ade81d0f010f3ca118690bfacb1f714742'
if (Test-Path -LiteralPath $OutputDirectory) { throw "Choose a fresh output directory: $OutputDirectory" }
$out = (New-Item -ItemType Directory -Path $OutputDirectory).FullName
$gpu = @(Get-CimInstance Win32_VideoController | Where-Object Name -eq 'AMD Radeon RX 9070')
$cpu = (Get-CimInstance Win32_Processor).Name.Trim()
$os = Get-CimInstance Win32_OperatingSystem
$toolchain = (Get-Command g++.exe).Source
$compiler = (& $toolchain -dumpfullversion).Trim()
$architecture = (& $toolchain -dumpmachine).Trim()
$sdk = (& dotnet --version).Trim()
$sha = (& git -C $dependency rev-parse HEAD).Trim()
$metadata = [ordered]@{
    cpu=$cpu; gpu=@($gpu.Name); driver=@($gpu.DriverVersion); windowsBuild=$os.BuildNumber
    gcc=$compiler; target=$architecture; dotnetSdk=$sdk; beresta=$sha
    gran=(& git -C $project rev-parse HEAD).Trim()
    baselineSha256=(Get-FileHash -LiteralPath $baseline).Hash
    session=(Get-Process -Id $PID).SessionId
}
$metadata | ConvertTo-Json | Set-Content (Join-Path $out 'environment.json') -Encoding utf8
if ($metadata.session -eq 0 -or ![Environment]::UserInteractive) {
    throw 'The C.5 benchmark requires a logged-in interactive Windows desktop'
}
if ($cpu -ne 'AMD Ryzen 5 5600X 6-Core Processor' -or $gpu.Count -ne 1 -or
    $gpu[0].DriverVersion -ne '32.0.32029.2010' -or $os.BuildNumber -ne '26300') {
    throw 'Host differs from the C.5 Windows/RX 9070 reference; see environment.json'
}
if ($compiler -ne '15.2.0' -or $architecture -notmatch '^x86_64' -or $sha -ne $expectedBeresta -or
    $sdk -ne '9.0.305') { throw 'Toolchain or Beresta differs from C.5; see environment.json' }
$make = (Get-Command -Name mingw32-make.exe,make.exe -ErrorAction SilentlyContinue | Select-Object -First 1).Source
if (!$make) { throw 'GNU Make for Windows is required' }
$apps = Join-Path $out 'apps'
$bundle = (New-Item -ItemType Directory -Path (Join-Path $apps 'Gran') -Force).FullName
$previousAdapter = $env:GRAN_ADAPTER
Push-Location -LiteralPath $project
try {
    if ($env:GRAN_GPU_VALIDATION -or $env:GRAN_REQUIRE_GPU_VALIDATION) { throw 'GPU validation must be disabled' }
    $env:GRAN_ADAPTER = 'RX 9070'
    & $make -C $dependency -j2 DEBUG=0 bin/libberesta.a
    $makeDependency = $dependency.Replace('\','/')
    & $make -j2 DEBUG=0 NATIVE=1 VULKAN=0 "BERESTA_DIR=$makeDependency" bin/libgran.a
    $libs = '-ld3d11','-ld3d12','-ldxgi','-ldxguid','-ldwmapi','-lshcore','-limm32',
        '-luiautomationcore','-loleaut32','-lole32','-luuid','-luser32','-lgdi32','-lshell32'
    $exe = Join-Path $bundle 'Gran.exe'
    & $toolchain -std=c++17 -O2 -DNDEBUG -Iinclude "-I$dependency/include" (Join-Path $PSScriptRoot 'gran/main.cpp') bin/libgran.a "$dependency/bin/libberesta.a" -static @libs -o $exe
    & (Join-Path (Split-Path $toolchain) 'strip.exe') --strip-all $exe
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'gran/form.xml') -Destination $bundle
    $probe = Join-Path $out 'probe'
    & dotnet publish (Join-Path $PSScriptRoot 'probe/Probe.csproj') -c Release --artifacts-path (Join-Path $out 'obj') -o $probe -p:UseSharedCompilation=false --disable-build-servers
    $samples = Join-Path $out 'candidate.jsonl'
    & (Join-Path $PSScriptRoot 'run.ps1') -Apps $apps -Probe (Join-Path $probe 'Probe.exe') -Results $samples -CasesToRun Gran
    $compareArgs = @((Join-Path $PSScriptRoot 'compare.py'), $baseline, $samples, '--cases', 'Gran',
        '--explanations', $Explanations)
    if ($Summary) { $compareArgs += @('--summary', $Summary) }
    & python -X utf8 -B @compareArgs
} finally {
    Pop-Location
    $env:GRAN_ADAPTER = $previousAdapter
}
