$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
cmake -S . -B build -A x64
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
cmake --build build --config Release --target dvd_filter_VST3 dvd_filter_test --parallel 3
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
$bundle = Get-ChildItem 'build/dvd_filter_artefacts/Release/VST3' -Filter '*.vst3' | Select-Object -First 1
if (-not $bundle) { throw 'VST3 bundle not found' }
Compress-Archive -Path $bundle.FullName -DestinationPath 'dvd.filterbank-0.2.0-Windows-x64.zip' -Force
Write-Host 'Build complete: dvd.filterbank-0.2.0-Windows-x64.zip'
