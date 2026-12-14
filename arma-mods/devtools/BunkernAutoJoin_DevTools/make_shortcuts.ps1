# Creates the two desktop shortcuts for Bunkern Auto Join.
param([switch]$Direct)
$launch = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernAutoJoin_DevTools\launch.ps1"
$icon = "E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe,0"
$desktop = [Environment]::GetFolderPath("Desktop")
$shell = New-Object -ComObject WScript.Shell
$extra = ""
if ($Direct) { $extra = " -Direct" }
foreach ($s in @(@("prod", "Arma Reforger - BUNKERN Reforged"), @("dev", "Arma Reforger - BUNKERN Dev"))) {
    $lnk = $shell.CreateShortcut((Join-Path $desktop ($s[1] + ".lnk")))
    $lnk.TargetPath = "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe"
    $lnk.Arguments = "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$launch`" -Target " + $s[0] + $extra
    $lnk.IconLocation = $icon
    $lnk.Description = "Start Arma Reforger and join " + $s[1].Substring(16)
    $lnk.Save()
    $lnk.FullName
}
