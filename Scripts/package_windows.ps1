$ErrorActionPreference = "Stop"

$RootDir = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $RootDir "Builds\Windows"
$DistDir = Join-Path $RootDir "Dist\GraintableSynth-Windows-x64"

cmake -S $RootDir -B $BuildDir -G "Visual Studio 17 2022" -A x64
cmake --build $BuildDir --config Release --parallel
ctest --test-dir $BuildDir -C Release --output-on-failure

New-Item -ItemType Directory -Force -Path $DistDir | Out-Null
Copy-Item -Recurse -Force (Join-Path $BuildDir "GraintableSynth_artefacts\Release\VST3\Graintable Synthesizer.vst3") $DistDir
Copy-Item -Recurse -Force (Join-Path $BuildDir "GraintableSynth_artefacts\Release\Standalone\Graintable Synthesizer.exe") $DistDir
Copy-Item -Recurse -Force (Join-Path $RootDir "Resources\FactoryPresets") (Join-Path $DistDir "FactoryPresets")

Write-Host "Windows Release package created at: $DistDir"
Write-Host "To install VST3 system-wide, copy 'Graintable Synthesizer.vst3' to 'C:\Program Files\Common Files\VST3\'."
