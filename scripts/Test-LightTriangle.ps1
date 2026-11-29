[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$testDir = Join-Path $root '.local\tests'
New-Item -ItemType Directory -Path $testDir -Force | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = @(& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)[0]
if (!$vs) { throw 'MSVC C++ build tools not found.' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars32.bat'
Push-Location $root
try {
    # Igual que Test-RacePalette.ps1: vcvars32.bat escribe en stderr aunque funcione.
    $compileLog = Join-Path $testDir 'light-compile.log'
    $command = 'call "' + $vcvars + '" >nul 2>&1 && cl /nologo /W3 /Fe:.local\tests\light-triangle-test.exe /Fo:.local\tests\light-triangle-test.obj tests\light_triangle_test.c > "' + $compileLog + '" 2>&1'
    & cmd.exe /c $command | Out-Null
    if ($LASTEXITCODE -ne 0) { Get-Content $compileLog; throw 'Light triangle test compilation failed.' }
    & (Join-Path $testDir 'light-triangle-test.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Light triangle tests failed.' }
} finally { Pop-Location }
