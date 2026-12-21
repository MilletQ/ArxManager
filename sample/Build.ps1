param(
    [ValidateRange(2020,2024)][int]$Year = 2020,
    [string]$ObjectArxRoot = "$PSScriptRoot\..\.sdk\$Year"
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$dir = "$root\out\ShowTest\$Year"
$major = if ($Year -eq 2020) { 23 } else { 24 }
New-Item -ItemType Directory -Path $dir,"$root\obj\sample" -Force | Out-Null
Push-Location "$root\obj\sample"
try {
    & "$root\setup\Ribbon.ps1" -Destination "$dir\ShowTest.en.cuix" -Sample
    & "$root\setup\Ribbon.ps1" -Destination "$dir\ShowTest.zh.cuix" -Sample -Chinese
    & cl /nologo /std:c++17 /utf-8 /MD /LD /O2 /EHsc /DUNICODE /D_UNICODE /D_ACRXAPP /DNOMINMAX /DNDEBUG "/I$ObjectArxRoot\inc" "/I$ObjectArxRoot\inc-x64" "$PSScriptRoot\ShowTest.cpp" /link "/LIBPATH:$ObjectArxRoot\lib-x64" rxapi.lib AcPal.lib "acdb$major.lib" "ac1st$major.lib" "acge$major.lib" accore.lib acad.lib user32.lib '/export:acrxGetApiVersion,PRIVATE' /IMPLIB:ShowTest.lib "/OUT:$dir\ShowTest.arx"
    if ($LASTEXITCODE) { throw 'Could not build ShowTest' }
} finally { Pop-Location }
