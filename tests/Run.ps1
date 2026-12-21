$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$dir = "$root\obj\tests"
New-Item -ItemType Directory -Path $dir -Force | Out-Null
Push-Location $dir
try {
    foreach ($v in 1,2) {
        & cl /nologo /LD /EHsc /utf-8 "/DVERSION=$v" "$PSScriptRoot\Fixture.cpp" "/Fe:v$v.dll"
        if ($LASTEXITCODE) { throw "Fixture $v failed" }
    }
    & cl /nologo /std:c++17 /utf-8 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX "$PSScriptRoot\ManagerTests.cpp" "$root\src\Manager.cpp" "$root\obj\setup\Setup.res" ole32.lib /link /SUBSYSTEM:CONSOLE
    if ($LASTEXITCODE) { throw 'Test build failed. Run setup/Build.ps1 first.' }
    & .\ManagerTests.exe
    if ($LASTEXITCODE) { throw "Tests failed: $LASTEXITCODE" }
} finally { Pop-Location }
