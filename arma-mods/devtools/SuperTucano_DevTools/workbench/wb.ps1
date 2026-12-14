# Run Arma Reforger Workbench with a plugin against the SuperTucano project.
# usage: wb.ps1 -Plugin <PluginClass> [-Extra "<more args>"] [-WaitFiles a,b,c] [-DoneMarker <text in console.log>]
#  -WaitFiles : relative paths (to the mod root) that must exist (and be stable) before Workbench is closed.
#  -DoneMarker: text that must appear in console.log before Workbench is closed.
param([string]$Plugin, [string]$Extra = "", [string[]]$WaitFiles = @(), [string]$DoneMarker = "", [int]$TimeoutSec = 1500)
$wb = "E:\SteamLibrary\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
$mod = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\SuperTucano"
$addonsDir = "E:/SteamLibrary/steamapps/common/Arma Reforger/addons,E:/ArmaReforger/Mods/addons,C:/Users/onlin/Documents/My Games/ArmaReforgerWorkbench/addons"
$argList = "-gproj `"$mod\addon.gproj`" -addonsDir `"$addonsDir`" -wbModule=ResourceManager -plugin=$Plugin $Extra"
$before = Get-Date
$p = Start-Process -FilePath $wb -ArgumentList $argList -WorkingDirectory (Split-Path $wb) -PassThru
$deadline = $before.AddSeconds($TimeoutSec)
$logDir = $null
while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 3
    $dlg = Get-Process -Id $p.Id -ErrorAction SilentlyContinue
    if ($dlg -and $dlg.MainWindowTitle -like "*Authorization*") {
        Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
        $cond = New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ProcessIdProperty, $p.Id)
        foreach ($w in [System.Windows.Automation.AutomationElement]::RootElement.FindAll([System.Windows.Automation.TreeScope]::Children, $cond)) {
            foreach ($e in $w.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) {
                if ($e.Current.ControlType.ProgrammaticName -eq "ControlType.Text") { "DIALOG: " + ($e.Current.Name -replace "`n", " ") }
            }
        }
        Stop-Process -Id $p.Id -Force
        "ABORTED: Workbench asked for script authorization ('" + $dlg.MainWindowTitle + "')"
        break
    }
    if (-not $logDir) {
        $logDir = Get-ChildItem "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\logs" | Where-Object { $_.CreationTime -ge $before.AddSeconds(-5) } | Sort-Object CreationTime | Select-Object -Last 1
    }
    if ($WaitFiles.Count -eq 0 -and $DoneMarker -eq "") { continue }
    $ok = $true
    foreach ($f in $WaitFiles) { if (-not (Test-Path (Join-Path $mod $f))) { $ok = $false; break } }
    if ($ok -and $DoneMarker -ne "" -and $logDir) {
        $c = Get-Content (Join-Path $logDir.FullName "console.log") -Raw -ErrorAction SilentlyContinue
        if (-not $c -or -not $c.Contains($DoneMarker)) { $ok = $false }
    }
    if ($ok) {
        Start-Sleep -Seconds 8   # let writes and the resource DB settle
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
        "closed after outputs appeared"
        break
    }
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; "TIMEOUT - killed" }
"elapsed: " + [int]((Get-Date) - $before).TotalSeconds + " s"
"log: " + $logDir.FullName
foreach ($f in $WaitFiles) { "{0}  {1}" -f (Test-Path (Join-Path $mod $f)), $f }
