# C.5 compact form benchmark

## P.11 CI regression check

The performance workflow builds Gran UI on the reference Windows desktop and runs one warm-up plus five measured launches. It compares the medians of startupMs, privateBytes, frameMs and payloadBytes against the original C.5 JSONL. A metric fails when its median exceeds 110% of its original value. The frame metric measures visible updates with the original 50 ms timer. Missing or duplicate rounds and mismatched geometry or DPI invalidate the run.

Pull requests run the comparator tests on GitHub-hosted Ubuntu. The Windows job requires PowerShell 7.4 or later and runs on pushes to main or manual dispatch on main, on an interactive Windows x64 runner labelled `gran-c5-rx9070`. It verifies the reference CPU, GPU, driver, Windows build, toolchain and Beresta revision. The GitHub job summary reports the comparison. The artifact retains the input observations and environment. A manual dispatch can document a reason for a specific metric using the explanations JSON input, for that run only. To run locally, pass the pinned Beresta checkout and a fresh output directory to `run-gran-ci.ps1`.

On the same RX 9070 machine the median private commit was 88.09 MiB for the minimal D3D12 swap-chain example, 98.02 MiB for an empty Gran UI window and 98.59 MiB for the form. In a separate diagnostic series, D3D12CreateDevice added 42.66 MiB and the first Present call added 39.74 MiB in the minimal example. [Memory measurements and raw data](memory/README.md)

[Russian instructions and build flags](README.md) · [Raw Windows x64 observations](windows-x64-2026-12-19.jsonl)

The five Release applications have a 960×620 client area, a heading, eight channel labels and eight progress indicators. Every 50 ms the timer advances each value by one, modulo 101. Each bar is 880 logical pixels wide. The Windows probe reads the visible client area, so the window must remain unobstructed.

Run `run.ps1` with the deployment root (`-Apps`), the published `Probe.exe` (`-Probe`) and a fresh JSONL output path (`-Results`). The script runs one warm-up for each framework followed by five measured rounds. Each launch starts a fresh process. The first framework rotates each round. Exclude round zero when computing medians.

| Windows x64, 2026-12-19 | Warm startup (ms) | Private bytes (MiB) | Visible interval (ms) | P95 interval (ms) | Deployment (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Gran UI (D3D12) | 284.41 | 98.56 | 50.00 | 56.05 | 5.17 |
| Qt Widgets 6.8.3 | 215.02 | 9.15 | 49.98 | 56.30 | 23.15 |
| Qt Quick 6.8.3 | 240.49 | 65.09 | 50.01 | 56.14 | 37.01 |
| Electron 45.8.2 | 357.27 | 143.14 | 49.87 | 62.98 | 357.72 |
| WPF (.NET 9.0.9) | 465.02 | 74.95 | 62.50 | 69.53 | 134.51 |

Windows 11 Pro build 26300, Ryzen 5 5600X, Radeon RX 9070 driver 32.0.32029.2010, 96 DPI. The table shows medians across the five measured launches. Startup runs from process launch until the probe detects at least six horizontal bands in the visible form. Private bytes sum the live process tree 1.5 seconds later. The deployment size includes the local runtime and resources, measured as the sum of file lengths in bytes.

For each launch the probe samples visible pixel changes for 6.5 seconds, then calculates the median and 95th percentile of the observed intervals. This describes update cadence with the timer and compositor active. GPU rendering cost and maximum throughput require a separate measurement. The longest gap between samples was 17.96 ms. Warm startup varied across rounds, including a 681 ms Electron launch.
