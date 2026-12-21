param([string]$SdkDir)
$ErrorActionPreference = 'Stop'
$options = @('/nologo', '/v:minimal', '/p:Configuration=Release', '/p:Platform=x64')
if ($SdkDir) { $options += "/p:ObjectArxSdkDir=$((Resolve-Path -LiteralPath $SdkDir).Path)" }
& msbuild "$PSScriptRoot\ArxManager.Setup.vcxproj" @options
if ($LASTEXITCODE) { throw 'Installer build failed' }
