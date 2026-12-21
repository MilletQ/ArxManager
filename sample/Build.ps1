param(
    [ValidateRange(2020,2024)][int]$Year = 2020,
    [string]$ObjectArxRoot
)
$ErrorActionPreference = 'Stop'
$options = @('/nologo', '/v:minimal', '/p:Configuration=Release', '/p:Platform=x64', "/p:AcadYear=$Year")
if ($ObjectArxRoot) { $options += "/p:ObjectArxRoot=$((Resolve-Path -LiteralPath $ObjectArxRoot).Path)" }
& msbuild "$PSScriptRoot\ShowTest.vcxproj" @options
if ($LASTEXITCODE) { throw 'Could not build ShowTest' }
