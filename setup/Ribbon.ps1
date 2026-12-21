param([Parameter(Mandatory)][string]$Destination, [switch]$Chinese, [switch]$Sample)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.IO.Compression.FileSystem

# 分别绘制两种尺寸，保留透明背景。
function New-ButtonIcon([string]$Kind, [int]$Size) {
    $bitmap = [Drawing.Bitmap]::new($Size, $Size)
    $g = [Drawing.Graphics]::FromImage($bitmap)
    $g.SmoothingMode = 'AntiAlias'
    $g.ScaleTransform($Size / 32.0, $Size / 32.0)
    function Draw-Shape([string]$Color, [int[]]$XY) {
        $points = for ($i=0; $i -lt $XY.Length; $i+=2) {
            [Drawing.Point]::new($XY[$i], $XY[$i+1])
        }
        $brush = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($Color))
        try { $g.FillPolygon($brush, [Drawing.Point[]]$points) } finally { $brush.Dispose() }
    }
    if ($Kind -eq 'ARXMANAGER') {
        Draw-Shape '#123F66' @(1,3,31,3,31,29,1,29)
        Draw-Shape '#C7EAFF' @(3,5,29,5,29,27,3,27)
        foreach ($y in 9,16,23) {
            Draw-Shape '#205682' @(6,($y-1),26,($y-1),26,($y+1),6,($y+1))
            $x = if ($y -eq 16) { 21 } elseif ($y -eq 9) { 10 } else { 14 }
            $g.FillEllipse([Drawing.Brushes]::MidnightBlue, $x-4, $y-4, 8, 8)
            $g.FillEllipse([Drawing.Brushes]::Orange, $x-3, $y-3, 6, 6)
        }
    } else {
        Draw-Shape '#123F66' @(1,8,14,1,27,8,27,23,14,30,1,23)
        Draw-Shape '#7BD6FF' @(3,9,14,3,25,9,14,15)
        Draw-Shape '#319BE4' @(3,11,13,17,13,27,3,22)
        Draw-Shape '#1762AA' @(15,17,25,11,25,22,15,27)
        Draw-Shape '#DDF8FF' @(3,9,14,14,25,9,25,11,15,16,15,27,13,27,13,16,3,11)
        $g.FillEllipse([Drawing.Brushes]::DarkGreen, 14, 14, 18, 18)
        $g.FillEllipse([Drawing.Brushes]::LimeGreen, 15, 15, 16, 16)
        if ($Kind -eq 'AMLOAD') {
            $g.FillRectangle([Drawing.Brushes]::White, 21, 17, 4, 12)
            $g.FillRectangle([Drawing.Brushes]::White, 17, 21, 12, 4)
        } else { Draw-Shape '#FFFFFF' @(20,18,28,23,20,28) }
    }
    $g.Dispose()
    return $bitmap
}

if ($Sample) {
    $group = 'AMSHOWTEST'
    $title = 'ShowTest'
    $labels = [ordered]@{ AMSHOWTEST = 'Show Test' }
    if ($Chinese) { $labels.AMSHOWTEST = '显示测试' }
} else {
    $group = 'ARXMANAGER'
    $title = 'ArxManager'
    $labels = [ordered]@{ AMLOAD = 'Load ARX'; ARXMANAGER = 'Manage Plugins' }
    if ($Chinese) { $labels = [ordered]@{ AMLOAD = '载入 ARX 插件'; ARXMANAGER = '管理插件' } }
}
$caption = if ($Chinese) { '开发调试' } else { 'Development' }
$file = [IO.File]::Create($Destination)
$zip = [IO.Compression.ZipArchive]::new($file, [IO.Compression.ZipArchiveMode]::Create)
function Add-Xml([string]$Name, [string]$Content) {
    $writer = [IO.StreamWriter]::new($zip.CreateEntry($Name).Open(), [Text.UTF8Encoding]::new($false))
    try { $writer.Write('<?xml version="1.0" encoding="utf-8"?>' + $Content) }
    finally { $writer.Dispose() }
}
try {
    $version = 'MajorVersion="23" MinorVersion="1" UserVersion="0"'
    $rev = "<ModifiedRev $version/>"
    $macros = $buttons = ''
    $parts = @('Header.cui', 'MenuGroup.cui', 'RibbonRoot.cui')
    foreach ($cmd in $labels.Keys) {
        $label = $labels[$cmd]
        foreach ($size in 16,32) {
            $name = "$cmd$size.png"
            $parts += $name
            $icon = New-ButtonIcon $cmd $size
            $stream = $zip.CreateEntry($name).Open()
            try { $icon.Save($stream, [Drawing.Imaging.ImageFormat]::Png) }
            finally { $stream.Dispose(); $icon.Dispose() }
        }
        $macros += @"
<MenuMacro UID="ID_$cmd"><Macro type="Any"><Revision $version/>$rev
<Name xlate="true">$label</Name><Command>^C^C_$cmd </Command>
<HelpString xlate="true">$label</HelpString>
<SmallImage Name="$($cmd)16.png"/><LargeImage Name="$($cmd)32.png"/>
<CLICommand xlate="true">$cmd</CLICommand></Macro></MenuMacro>
"@
        $buttons += @"
<RibbonCommandButton UID="BUTTON_$cmd" Text="$label" ButtonStyle="LargeWithText" MenuMacroID="ID_$cmd">$rev</RibbonCommandButton>
"@
    }
    Add-Xml 'Header.cui' @"
<CustSection><FileVersion MajorVersion="0" MinorVersion="6" IncrementalVersion="1" UserVersion="0"/>
<Header><CommonConfiguration><CommonItems>$rev</CommonItems></CommonConfiguration></Header></CustSection>
"@
    Add-Xml 'MenuGroup.cui' @"
<MenuGroup Name="$group" DisplayName="$title"><MacroGroup Name="MACROS_$group" Citizen="A">$macros</MacroGroup></MenuGroup>
"@
    Add-Xml 'RibbonRoot.cui' @"
<RibbonRoot>
  <RibbonPanelSourceCollection>
    <RibbonPanelSource UID="PANEL_$group" Text="$caption" HiddenInEditor="false">$rev
      <Name xlate="true">$caption</Name><Alias>PANEL_$group</Alias>
      <RibbonRow UID="ROW_$group">$rev$buttons</RibbonRow>
    </RibbonPanelSource>
  </RibbonPanelSourceCollection>
  <RibbonTabSourceCollection>
    <RibbonTabSource Text="$title" UID="TAB_$group" WorkspaceBehavior="AddTabOnly">$rev
      <Name xlate="true">$title</Name><Alias>TAB_$group</Alias>
      <RibbonPanelSourceReference UID="REF_$group" PanelId="PANEL_$group" ResizeStyle="Default">$rev</RibbonPanelSourceReference>
    </RibbonTabSource>
  </RibbonTabSourceCollection>
</RibbonRoot>
"@
    $relations = $metadata = ''
    $time = [DateTime]::UtcNow.ToString('o')
    $index = 0
    foreach ($name in $parts) {
        $index++
        $kind = if ($name.EndsWith('.png')) { 'Image' } else { 'CUI' }
        $relations += '<Relationship Id="part{0}" Type="{1}" Target="/{2}"/>' -f $index,$kind,$name
        $metadata += '<PartData PartData_Name="/{0}" PartData_Modified="{1}"/>' -f $name,$time
    }
    Add-Xml '_rels/.rels' ('<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'+$relations+'</Relationships>')
    Add-Xml 'Menu_Package_Info.xml' "<MenuPackageParts>$metadata</MenuPackageParts>"
    Add-Xml '[Content_Types].xml' @'
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="cui" ContentType="text/xml"/>
  <Default Extension="xml" ContentType="text/xml"/>
  <Default Extension="png" ContentType="image/png"/>
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
</Types>
'@
} finally { $zip.Dispose() }

if (!$Sample -and !$Chinese) {
    $iconPath = Join-Path (Split-Path $Destination) 'ArxManager.ico'
    $writer = [IO.BinaryWriter]::new([IO.File]::Create($iconPath))
    try {
        $sizes = 16,32,48,256
        $writer.Write([uint16]0)
        $writer.Write([uint16]1)
        $writer.Write([uint16]$sizes.Count)
        $data = [IO.MemoryStream]::new()
        foreach ($size in $sizes) {
            $png = [IO.MemoryStream]::new()
            $img = New-ButtonIcon AMLOAD $size
            $img.Save($png, [Drawing.Imaging.ImageFormat]::Png)
            $img.Dispose()
            $writer.Write([byte]($size % 256))
            $writer.Write([byte]($size % 256))
            $writer.Write([uint16]0)
            $writer.Write([uint16]1)
            $writer.Write([uint16]32)
            $writer.Write([uint32]$png.Length)
            $writer.Write([uint32](6 + 16 * $sizes.Count + $data.Length))
            $png.WriteTo($data)
            $png.Dispose()
        }
        $writer.Write($data.ToArray())
        $data.Dispose()
    } finally { $writer.Dispose() }
}
