$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE) { throw 'Configure failed' }
cmake --build build
if ($LASTEXITCODE) { throw 'Build failed' }
ctest --test-dir build --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
