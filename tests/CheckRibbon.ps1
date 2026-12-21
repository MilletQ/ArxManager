param([Parameter(Mandatory)][int]$AutoCADProcessId)

# 桌面版验收。在 Windows PowerShell 中运行，指定已打开测试图纸的 AutoCAD 进程。
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
$process = Get-Process -Id $AutoCADProcessId
if ($process.ProcessName -ne 'acad' -or !$process.MainWindowHandle) { throw 'Expected an AutoCAD desktop window.' }
$element = [Windows.Automation.AutomationElement]
$window = $element::FromHandle($process.MainWindowHandle)
function Get-RibbonControl([string]$Id) {
    $condition = [Windows.Automation.PropertyCondition]::new($element::AutomationIdProperty, $Id)
    $controls = $window.FindAll([Windows.Automation.TreeScope]::Descendants, $condition)
    if ($controls.Count -ne 1 -or $controls[0].Current.IsOffscreen) {
        throw "Expected one visible $Id, found $($controls.Count)."
    }
    return $controls[0]
}

$tab = Get-RibbonControl 'ARXMANAGER.TAB_ARXMANAGER'
$tab.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke()
Start-Sleep -Milliseconds 500
foreach ($id in 'ID_AMLOAD_RibbonItemControl', 'ID_ARXMANAGER_RibbonItemControl') {
    $button = Get-RibbonControl $id
    if (!$button.Current.IsEnabled) { throw "$id is disabled." }
    Write-Output "PASS $id"
}
