$ErrorActionPreference = "Stop"

Set-Location $PSScriptRoot

$BuildDir = "build-win"
$BuildType = "Release"

Write-Host "=== Building NOCTURN.sequencer v1.9.0.0 (VST3 + Standalone) ==="

cmake -S . -B $BuildDir -DNOCTURN_ENABLE_LIBUSB=ON
cmake --build $BuildDir --config $BuildType --parallel

Write-Host ""
Write-Host "=== Build Complete ==="
Write-Host "VST3:       $env:CommonProgramFiles\VST3\NOCTURN.sequencer.vst3"
Write-Host "Standalone: $BuildDir\NovationNocturnAutocrap_artefacts\$BuildType\Standalone\NOCTURN.sequencer.exe"
