$ErrorActionPreference = "Stop"

Set-Location $PSScriptRoot

$BuildDir = "build-win"
$BuildType = "Release"

Write-Host "=== Building Novation Nocturn Autocrap (VST3 + Standalone) ==="

cmake -S . -B $BuildDir -DNOCTURN_ENABLE_LIBUSB=ON
cmake --build $BuildDir --config $BuildType --parallel

Write-Host ""
Write-Host "=== Build Complete ==="
Write-Host "VST3:       $env:CommonProgramFiles\VST3\Novation Nocturn Autocrap.vst3"
Write-Host "Standalone: $BuildDir\NovationNocturnAutocrap_artefacts\$BuildType\Standalone\Novation Nocturn Autocrap.exe"
