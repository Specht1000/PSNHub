param(
    [switch]$Demo,
    [switch]$Connect,
    [switch]$Fullscreen,
    [switch]$SmokeTest,
    [string]$Screenshot = "",
    [int]$Tab = -1,
    [string]$Theme = "",
    [string]$Lang = "",
    [string]$QtRoot = "",
    [string]$CompilerBin = ""
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if (-not $QtRoot) { $QtRoot = Join-Path $projectRoot '.tools\Qt\6.8.3\mingw_64' }
if (-not $CompilerBin) { $CompilerBin = Join-Path $projectRoot '.tools\Qt\Tools\mingw1310_64\bin' }
$executable = Join-Path $projectRoot 'build\SpechtHub.exe'
if (-not (Test-Path -LiteralPath $executable)) { throw 'Build the native application first: .\scripts\build.ps1' }
$appArguments = @()
if ($Demo) { $appArguments += '--demo' }
if ($Connect) { $appArguments += '--connect' }
if ($Fullscreen) { $appArguments += '--fullscreen' }
if ($SmokeTest) { $appArguments += '--smoke-test' }
if ($Tab -ge 0) { $appArguments += @("--tab", "$Tab") }
if ($Theme) { $appArguments += @("--theme", $Theme) }
if ($Lang) { $appArguments += @("--lang", $Lang) }
if ($Screenshot) { $appArguments += @('--screenshot', $Screenshot) }
$previousPath = $env:PATH
try {
    $env:PATH = "$(Join-Path $QtRoot 'bin');$CompilerBin;$previousPath"
    & $executable @appArguments
    if ($LASTEXITCODE -ne 0) { throw "SpechtHub exited with code $LASTEXITCODE" }
} finally {
    $env:PATH = $previousPath
}
