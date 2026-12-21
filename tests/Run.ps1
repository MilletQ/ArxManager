$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (!(Test-Path -LiteralPath "$root\obj\setup\Setup.res")) { throw 'Run setup/Build.ps1 first.' }
& msbuild "$PSScriptRoot\ArxManager.Tests.vcxproj" /nologo /v:minimal /p:Configuration=Release /p:Platform=x64 /p:BuildProjectReferences=false
if ($LASTEXITCODE) { throw 'Test build failed' }
Push-Location "$root\obj\tests\Release"
try {
    & .\ManagerTests.exe
    if ($LASTEXITCODE) { throw "Tests failed: $LASTEXITCODE" }
} finally { Pop-Location }
