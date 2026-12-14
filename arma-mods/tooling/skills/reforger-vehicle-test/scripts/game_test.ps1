# Launch Arma Reforger (diag) with one of our mod projects and its scripted test, wait for it to finish.
# usage: game_test.ps1 -Mod <ModId> -Flag <testflag> [-Mode <mode>] [-World "<{GUID}worlds/...ent>"] [-WaitIdleSec 180] [-TimeoutSec 600] [-Extra "<args>"]
#  -Flag   : the CLI flag the mod's AutoTest reads, without the dash (e.g. a29test, tdpfrtest, nhfrtest)
#  -Mode   : passed as -<Flag>=<Mode>
#  -ProfileDir: game profile dir (logs in <Profile>\logs, screenshots in <Profile>\profile\*.bmp);
#            default <ModId>_DevTools\testprofile next to the addon
# The user asked that the game only starts while they are idle: waits for $WaitIdleSec of no input.
# Use -WaitIdleSec 0 only when the user said "run now" / "resume testing".
param([string]$Mod, [string]$Flag, [string]$Mode = "", [int]$TimeoutSec = 600,
      [string]$World = "{77C41EA429B6AC35}worlds/GameMaster/GM_Arland.ent", [string]$Extra = "",
      [string]$ProfileDir = "", [int]$WaitIdleSec = 180, [int]$MaxWaitMin = 480, [switch]$DevDepsFirst)
#  -DevDepsFirst: search the Workbench projects before the downloaded mods, so a DEPENDENCY that is also one of our
#            projects (e.g. the Assault Vehicle Pack under the Rally Rebels) loads from its Workbench copy, not from the
#            user's last published copy in Mods\addons (same GUID; the first addons root wins - 2026-10-14)
$wbRoot = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench"
. (Join-Path $PSScriptRoot "addon_source.ps1")
if (Test-Path $Mod) { $modDir = (Resolve-Path $Mod).Path } else { $modDir = Join-Path "$wbRoot\addons" $Mod }
if (-not (Test-Path "$modDir\addon.gproj")) { "no addon.gproj in $modDir"; exit 1 }
if ($ProfileDir -eq "") { $ProfileDir = Join-Path $wbRoot ((Split-Path $modDir -Leaf) + "_DevTools\testprofile") }
New-Item -ItemType Directory -Force $ProfileDir | Out-Null

Add-Type @'
using System; using System.Runtime.InteropServices;
public class RfIdle { [StructLayout(LayoutKind.Sequential)] struct LII { public uint cbSize; public uint dwTime; }
 [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LII p);
 public static uint Seconds() { LII l = new LII(); l.cbSize=(uint)Marshal.SizeOf(l); GetLastInputInfo(ref l); return ((uint)Environment.TickCount - l.dwTime)/1000; } }
'@
# Never run next to another Arma Reforger instance (the user's own game, possibly on a server, or another
# test) - and the user must be idle. Parallel Claude sessions share this script: an exclusive lock file
# (released by Windows when the holder exits, even if killed) keeps their test runs from overlapping.
$lockPath = Join-Path $wbRoot "game_test.lock"
$lock = $null
$waitStart = Get-Date
$said = $false
$saidAhead = $false
# Waiters take the free slot in the order of test_priority.txt (Get-TestAhead in addon_source.ps1). "Ready" = this
# run could start as soon as the slot is free (user idle, no reservation); a running test game does not count.
$qw = New-TestWait $wbRoot $modDir "game"
while ($true) {
    $other = Get-Process ArmaReforgerSteam, ArmaReforgerSteamDiag, ArmaReforger_BE -ErrorAction SilentlyContinue
    $prio = Test-OtherPriority $wbRoot $modDir
    if ($prio -and -not $saidPrio) { "test slot reserved for $prio (game_test.priority) - waiting"; $saidPrio = $true }
    $ready = (-not $prio -and [RfIdle]::Seconds() -ge $WaitIdleSec)
    Update-TestWait $qw $ready
    # all game waiters turn ready at the same moment (the user goes idle): stay ready for 12 s before taking the slot,
    # so higher-ranked waiters have published their ready flag (polls are 5 s apart)
    if (-not $ready) { $readySince = $null } elseif (-not $readySince) { $readySince = Get-Date }
    $settled = ($readySince -and ((Get-Date) - $readySince).TotalSeconds -ge 12)
    $ahead = $null
    if ($ready) { $ahead = Get-TestAhead $wbRoot $qw }
    if ($ahead -and -not $saidAhead) { "higher-priority test waiting ($ahead, test_priority.txt) - waiting"; $saidAhead = $true }
    if ($settled -and -not $other -and -not $ahead) {
        try { $lock = [System.IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None') } catch { $lock = $null }
        if ($lock) {
            $info = [System.Text.Encoding]::UTF8.GetBytes("$Mod pid=$PID since " + (Get-Date -Format s))
            $lock.SetLength(0); $lock.Write($info, 0, $info.Length); $lock.Flush()
            break
        }
        if (-not $said) { "another test run holds $lockPath - waiting"; $said = $true }
    }
    if (((Get-Date) - $waitStart).TotalMinutes -gt $MaxWaitMin) {
        Remove-TestWait $qw
        if ($other) { "another Arma Reforger instance kept running - not launching" }
        elseif ($said) { "another test run kept the lock - not launching" }
        else { "user never idle - not launching" }
        exit 2
    }
    Start-Sleep -Seconds 5
}
Remove-TestWait $qw
"user idle for " + [RfIdle]::Seconds() + " s, no other game running - launching"

$exe = "E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteamDiag.exe"
$addonsDir = "E:/SteamLibrary/steamapps/common/Arma Reforger/addons,E:/ArmaReforger/Mods/addons,C:/Users/onlin/Documents/My Games/ArmaReforgerWorkbench/addons"
if ($DevDepsFirst) { $addonsDir = "E:/SteamLibrary/steamapps/common/Arma Reforger/addons,C:/Users/onlin/Documents/My Games/ArmaReforgerWorkbench/addons,E:/ArmaReforger/Mods/addons" }
$test = "-$Flag"
if ($Mode -ne "") { $test = "-$Flag=$Mode" }
$argList = "-gproj `"$modDir\addon.gproj`" -addonsDir `"$addonsDir`" -world `"$World`" -profile `"$ProfileDir`" -window -screenwidth 1600 -screenheight 900 -noBackend -maxFPS 60 $test $Extra"
$before = Get-Date
$p = Start-Process -FilePath $exe -ArgumentList $argList -WorkingDirectory (Split-Path $exe) -PassThru
"pid " + $p.Id
$deadline = $before.AddSeconds($TimeoutSec)
# Quick check first: the game must load our Workbench project, not the published packed copy (same GUID)
$src = $null
$sourceWrong = $false
while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 5
    if ($src) { continue }
    $ld = Get-ChildItem "$ProfileDir\logs" -Directory -ErrorAction SilentlyContinue | Where-Object { $_.CreationTime -ge $before.AddSeconds(-5) } | Sort-Object CreationTime | Select-Object -Last 1
    if ($ld) { $src = Test-AddonSource (Get-Content (Join-Path $ld.FullName "console.log") -Raw -ErrorAction SilentlyContinue) $modDir }
    if ($src) {
        $src.Msg
        if (-not $src.Ok) { $sourceWrong = $true; Stop-Process -Id $p.Id -Force; "killed - test results would come from the wrong copy"; break }
    }
}
if (-not $src) { "addon source NOT CHECKED (no Loaded addons list in the log)" }
if ($sourceWrong) { "exit 4: wrong addon source" }
elseif (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; "TIMEOUT - killed (start-up freezes happen; rerun once)" } else { "exited " + $p.ExitCode }
$log = Get-ChildItem "$ProfileDir\logs" -Directory | Sort-Object CreationTime | Select-Object -Last 1
"log: " + $log.FullName + "\console.log"
"profile: " + $ProfileDir
"elapsed " + [int]((Get-Date) - $before).TotalSeconds + " s"
$lock.Close()
if ($sourceWrong) { exit 4 }
