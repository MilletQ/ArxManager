param([Parameter(Mandatory)][string]$Build)
$ErrorActionPreference = 'Stop'
$version = [version]($env:ARXMANAGER_VERSION ?? '0.1.2')
$series = [ordered]@{
    '2020'='23.1'; '2021'='24.0'; '2022'='24.1'; '2023'='24.2'
    '2024'='24.3'; '2025'='25.0'; '2026'='25.1'; '2027'='26.0'
}
$components = ''
foreach ($year in $series.Keys) {
    $release = $series[$year]
    $components += @"
  <Components>
    <RuntimeRequirements OS="Win64" Platform="AutoCAD*" SeriesMin="R$release" SeriesMax="R$release"/>
    <ComponentEntry AppName="ArxManager$year" AppType="Arx" ModuleName="./Contents/$year/ArxManager.arx" LoadOnAutoCADStartup="True"/>
  </Components>
"@
}
$xml = @"
<?xml version="1.0" encoding="utf-8"?>
<ApplicationPackage SchemaVersion="1.0" AutodeskProduct="AutoCAD" Name="ArxManager" AppVersion="$version"
 ProductCode="{358D7059-07FB-4DFB-AC74-FAA8C637DFAD}" UpgradeCode="{D84C6A15-5323-455B-905B-6D96EC6D30C1}">
  <CompanyDetails Name="MilletQ"/>
  <Components>
    <RuntimeRequirements OS="Win64" Platform="AutoCAD*" SeriesMin="R23.1" SeriesMax="R26.0"/>
    <ComponentEntry AppName="ArxManagerRibbon" ModuleName="./Contents/ArxManager.en.cuix"
      ModuleNameChs="./Contents/ArxManager.zh.cuix" ModuleNameCht="./Contents/ArxManager.zh.cuix"/>
  </Components>
$components
</ApplicationPackage>
"@
[IO.File]::WriteAllText("$Build\PackageContents.xml", $xml)
foreach ($language in 'en','zh') {
    $path = "$Build\ArxManager.$language.cuix"
    & "$PSScriptRoot\Ribbon.ps1" -Destination $path -Chinese:($language -eq 'zh')
}
