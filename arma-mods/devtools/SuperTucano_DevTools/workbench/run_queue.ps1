# Run a queue of A-29 game tests unattended: for each mode, wait until the user is idle and no other
# Arma Reforger instance runs, compile/validate in Workbench (retry in 60 s if scripts are mid-edit),
# then launch the test. Results: one log folder per run in SuperTucano_DevTools\testprofile\logs.
# usage: run_queue.ps1 -Modes cockpit,perf [-World "<world>"] [-MaxWaitMin 600]
param([string[]]$Modes, [string]$World = "{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent", [int]$MaxWaitMin = 600, [int]$WaitIdleSec = 180)
$skill = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
Add-Type @'
using System; using System.Runtime.InteropServices;
public class RqIdle { [StructLayout(LayoutKind.Sequential)] struct LII { public uint cbSize; public uint dwTime; }
 [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LII p);
 public static uint Seconds() { LII l = new LII(); l.cbSize=(uint)Marshal.SizeOf(l); GetLastInputInfo(ref l); return ((uint)Environment.TickCount - l.dwTime)/1000; } }
'@
$start = Get-Date
foreach ($m in $Modes) {
    while ($true) {
        if (((Get-Date) - $start).TotalMinutes -gt $MaxWaitMin) { "gave up waiting before mode $m"; exit 2 }
        $other = Get-Process ArmaReforgerSteam, ArmaReforgerSteamDiag, ArmaReforger_BE -ErrorAction SilentlyContinue
        if ($other -or [RqIdle]::Seconds() -lt $WaitIdleSec) { Start-Sleep -Seconds 20; continue }
        $v = & "$skill\wb.ps1" -Mod SuperTucano -Plugin A29_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 240 | Out-String
        if ($v -notmatch "validation finished: \d+ resources, 0 failures" -or $v -match "SCRIPT\s+\(E\)") { "validation failed before $m - retrying in 60 s"; Start-Sleep -Seconds 60; continue }
        break
    }
    "=== $m === " + (Get-Date -Format "HH:mm:ss")
    & "$skill\game_test.ps1" -Mod SuperTucano -Flag a29test -Mode $m -World $World -TimeoutSec 360 -WaitIdleSec 0 | Select-Object -Last 4
}
"queue done " + (Get-Date -Format "HH:mm:ss")
