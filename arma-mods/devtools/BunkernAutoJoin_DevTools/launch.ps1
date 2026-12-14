# Bunkern Auto Join launcher (desktop shortcuts "Arma Reforger - BUNKERN Reforged" / "- BUNKERN Dev").
# Writes a one-time join request for the BunkernAutoJoin mod, then starts the game through Steam.
# usage: launch.ps1 -Target prod|dev [-Direct]
#  -Target : key in servers.txt (prod = BUNKERN Reforged, dev = BUNKERN Dev Server)
#  -Direct : start ArmaReforger_BE.exe directly with -addons (no Steam launch option needed)
# The mod only acts on a request younger than 15 min and deletes it when read, so normal launches never auto-join.
param([string]$Target = "prod", [switch]$Direct)

$game = "E:\SteamLibrary\steamapps\common\Arma Reforger"
$profileDir = "C:\Users\onlin\Documents\My Games\ArmaReforger\profile\BunkernAutoJoin"
$modGuid = "FF838D3E5E10342B"
# your Steam launch options, used only with -Direct
$steamOptions = "-addonDownloadDir E:\ArmaReforger\Mods -addonsDir E:\ArmaReforger\Mods -addonTempDir E:\ArmaReforger\Mods\temp"

Add-Type -AssemblyName System.Windows.Forms
function Say([string]$text) {
    [void][System.Windows.Forms.MessageBox]::Show($text, "Bunkern Auto Join")
}

if (Get-Process -Name "ArmaReforgerSteam" -ErrorAction SilentlyContinue) {
    Say "Arma Reforger is already running - close it first, then use the shortcut again."
    exit 1
}
if (Get-Process -Name "ArmaReforgerSteamDiag" -ErrorAction SilentlyContinue) {
    $answer = [System.Windows.Forms.MessageBox]::Show("An automated test game (Claude session) is running. Start your game anyway?", "Bunkern Auto Join", "YesNo")
    if ($answer -ne "Yes") { exit 1 }
}
if (-not (Test-Path "$profileDir\servers.txt")) {
    Say "Missing $profileDir\servers.txt"
    exit 1
}

$now = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
$request = "target=$Target`r`ntime=$now`r`n"
[System.IO.File]::WriteAllText("$profileDir\request.txt", $request, [System.Text.Encoding]::ASCII)

if ($Direct) {
    $argList = "-exe ArmaReforgerSteam.exe $steamOptions -addons $modGuid"
    Start-Process -FilePath "$game\ArmaReforger_BE.exe" -ArgumentList $argList -WorkingDirectory $game
} else {
    # needs "-addons FF838D3E5E10342B" in the Steam launch options
    Start-Process "steam://rungameid/1874880"
}
