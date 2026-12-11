param(
    [string]$QtRoot = "",
    [string]$CompilerBin = ""
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if (-not $QtRoot) { $QtRoot = Join-Path $projectRoot '.tools\Qt\6.8.3\mingw_64' }
if (-not $CompilerBin) { $CompilerBin = Join-Path $projectRoot '.tools\Qt\Tools\mingw1310_64\bin' }
$ninjaExe = Join-Path $projectRoot '.venv\Scripts\ninja.exe'
$compilerExe = Join-Path $CompilerBin 'g++.exe'
foreach ($required in @((Join-Path $QtRoot 'lib\cmake\Qt6\Qt6Config.cmake'), $ninjaExe, $compilerExe)) {
    if (-not (Test-Path -LiteralPath $required)) { throw "Missing build dependency: $required. See README.md." }
}
$previousPath = $env:PATH
try {
    $env:PATH = "$CompilerBin;$(Join-Path $QtRoot 'bin');$previousPath"
    & cmake -S $projectRoot -B (Join-Path $projectRoot 'build') -G Ninja "-DCMAKE_PREFIX_PATH=$QtRoot" "-DCMAKE_CXX_COMPILER=$compilerExe" "-DCMAKE_MAKE_PROGRAM=$ninjaExe" -DCMAKE_BUILD_TYPE=Debug
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
    & cmake --build (Join-Path $projectRoot 'build') --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'C++ build failed.' }
    & ctest --test-dir (Join-Path $projectRoot 'build') --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Native checks failed.' }
} finally {
    $env:PATH = $previousPath
}
