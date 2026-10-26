param(
    [switch]$NoPdb,
    [string]$SDL2Root = 'C:\SDL2-2.30.11',
    [string]$SDL2ImageRoot = 'C:\SDL2_image-2.8.8',
    [string]$SDL2TtfRoot = 'C:\SDL2_ttf-2.22.0'
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path $PSScriptRoot -Parent
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'Visual Studio C++ build tools were not found.' }
$buildArgs = @(
    (Join-Path $PSScriptRoot 'RegressionTests.vcxproj'),
    '/p:Configuration=Debug', '/p:Platform=x64', '/v:minimal', '/nologo',
    "/p:SDL2Root=$SDL2Root", "/p:SDL2ImageRoot=$SDL2ImageRoot", "/p:SDL2TtfRoot=$SDL2TtfRoot"
)
if ($NoPdb) { $buildArgs += "/p:ForceImportBeforeCppTargets=$PSScriptRoot\NoPdb.props" }
& $msbuild @buildArgs
if ($LASTEXITCODE -ne 0) { throw "Regression build failed with exit code $LASTEXITCODE." }

$previousPath = $env:PATH
try {
    $env:PATH = "$SDL2Root\lib\x64;$SDL2ImageRoot\lib\x64;$SDL2TtfRoot\lib\x64;$repoRoot\x64\Debug;$previousPath"
    Push-Location (Join-Path $repoRoot 'Enter_The_Gungeon_Imitation')
    try {
        & (Join-Path $repoRoot 'artifacts\tests\RegressionTests.exe')
        if ($LASTEXITCODE -ne 0) { throw "Regression tests failed with exit code $LASTEXITCODE." }
    }
    finally { Pop-Location }
}
finally { $env:PATH = $previousPath }
