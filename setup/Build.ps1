param([string]$SdkDir = "$PSScriptRoot\..\.sdk")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$build = Join-Path $root 'obj\setup'
$output = Join-Path $root 'out'
New-Item -ItemType Directory -Path $build,$output -Force | Out-Null
$series = [ordered]@{ '2020'='23.1'; '2021'='24.0'; '2022'='24.1'; '2023'='24.2'; '2024'='24.3' }
$components = ''
foreach ($year in $series.Keys) {
    $release = $series[$year]
    $sdk = Join-Path $SdkDir $year
    if (!(Test-Path -LiteralPath $sdk)) { $sdk = Join-Path $SdkDir "$year-R$release" }
    & msbuild "$root\ArxManager.vcxproj" /nologo /v:minimal /p:Configuration=Release /p:Platform=x64 "/p:AcadYear=$year" "/p:ObjectArxRoot=$sdk"
    if ($LASTEXITCODE) { throw "Build failed for AutoCAD $year" }
    $components += @"
  <Components>
    <RuntimeRequirements OS="Win64" Platform="AutoCAD*" SeriesMin="R$release" SeriesMax="R$release"/>
    <ComponentEntry AppName="ArxManager$year" AppType="Arx" ModuleName="./Contents/$year/ArxManager.arx" LoadOnAutoCADStartup="True"/>
  </Components>
"@
}
$xml = @"
<?xml version="1.0" encoding="utf-8"?>
<ApplicationPackage SchemaVersion="1.0" AutodeskProduct="AutoCAD" Name="ArxManager" AppVersion="0.1.0"
 ProductCode="{358D7059-07FB-4DFB-AC74-FAA8C637DFAD}" UpgradeCode="{D84C6A15-5323-455B-905B-6D96EC6D30C1}">
  <CompanyDetails Name="MilletQ"/>
  <Components>
    <RuntimeRequirements OS="Win64" Platform="AutoCAD*" SeriesMin="R23.1" SeriesMax="R24.3"/>
    <ComponentEntry AppName="ArxManagerRibbon" ModuleName="./Contents/ArxManager.en.cuix"
      ModuleNameChs="./Contents/ArxManager.zh.cuix" ModuleNameCht="./Contents/ArxManager.zh.cuix"/>
  </Components>
$components
</ApplicationPackage>
"@
[IO.File]::WriteAllText("$build\PackageContents.xml", $xml)
Push-Location $build
try {
    foreach ($language in 'en','zh') {
        $path = "$build\ArxManager.$language.cuix"
        & "$PSScriptRoot\Ribbon.ps1" -Destination $path -Chinese:($language -eq 'zh')
    }
    $inputs = @('PackageContents.xml', 'ArxManager.en.cuix', 'ArxManager.zh.cuix')
    $inputs += foreach ($year in $series.Keys) { "../../out/Release/$year/ArxManager.arx" }
    $inputs += '../../LICENSE'
    $id = 101
    $inputs | ForEach-Object { "$id RCDATA " + '"' + $_ + '"'; $id++ } | Set-Content 'Setup.rc' -Encoding ascii
    '1 ICON "ArxManager.ico"' | Add-Content 'Setup.rc' -Encoding ascii
    & rc /nologo Setup.rc
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    & cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX "$PSScriptRoot\Setup.cpp" Setup.res /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'" "/OUT:$output\ArxManager-Setup.exe"
    if ($LASTEXITCODE) { throw 'Installer build failed' }
} finally { Pop-Location }
