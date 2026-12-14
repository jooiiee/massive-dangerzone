# Launch Arma Reforger (diag) with the SuperTucano project and the -a29test harness, wait for completion.
param([string]$Mode = "", [int]$TimeoutSec = 600, [string]$World = "{77C41EA429B6AC35}worlds/GameMaster/GM_Arland.ent", [string]$Extra = "", [int]$WaitIdleSec = 180, [int]$MaxWaitMin = 240)
# The user asked that the game is only launched while they are idle: wait for $WaitIdleSec of no input.
Add-Type @'
using System; using System.Runtime.InteropServices;
public class A29Idle { [StructLayout(LayoutKind.Sequential)] struct LII { public uint cbSize; public uint dwTime; }
 [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LII p);
 public static uint Seconds() { LII l = new LII(); l.cbSize=(uint)Marshal.SizeOf(l); GetLastInputInfo(ref l); return ((uint)Environment.TickCount - l.dwTime)/1000; } }
'@
$waitStart = Get-Date
while ([A29Idle]::Seconds() -lt $WaitIdleSec) {
    if (((Get-Date) - $waitStart).TotalMinutes -gt $MaxWaitMin) { "user never idle - not launching"; exit 2 }
    Start-Sleep -Seconds 10
}
"user idle for " + [A29Idle]::Seconds() + " s - launching"
$exe = "E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteamDiag.exe"
$mod = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\SuperTucano"
$profile = "C:\Users\onlin\AppData\Local\Temp\claude\E--ArmaReforger-Mods\7aa31091-b07a-4d4b-9b87-f55b918a5bc9\scratchpad\a29profile"
New-Item -ItemType Directory -Force $profile | Out-Null
$addonsDir = "E:/SteamLibrary/steamapps/common/Arma Reforger/addons,E:/ArmaReforger/Mods/addons,C:/Users/onlin/Documents/My Games/ArmaReforgerWorkbench/addons"
$test = "-a29test"
if ($Mode -ne "") { $test = "-a29test=$Mode" }
$argList = "-gproj `"$mod\addon.gproj`" -addonsDir `"$addonsDir`" -world `"$World`" -profile `"$profile`" -window -screenwidth 1600 -screenheight 900 -noBackend -maxFPS 60 $test $Extra"
$before = Get-Date
$p = Start-Process -FilePath $exe -ArgumentList $argList -WorkingDirectory (Split-Path $exe) -PassThru
"pid " + $p.Id
$deadline = $before.AddSeconds($TimeoutSec)
while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; "TIMEOUT - killed" } else { "exited " + $p.ExitCode }
$log = Get-ChildItem "$profile\logs" -Directory | Sort-Object CreationTime | Select-Object -Last 1
"log: " + $log.FullName
"elapsed " + [int]((Get-Date) - $before).TotalSeconds
