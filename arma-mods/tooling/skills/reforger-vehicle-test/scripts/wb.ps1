# Run Arma Reforger Workbench with a plugin against one of our mod projects, then close it.
# usage: wb.ps1 -Mod <ModId> -Plugin <PluginClass> [-Extra "<args>"] [-WaitFiles a,b] [-DoneMarker <text>] [-TimeoutSec 1500]
#  -Mod       : project folder name under ArmaReforgerWorkbench\addons (or a full path to the addon folder)
#  -WaitFiles : paths relative to the mod root that must exist before Workbench is closed (asset builds); absolute paths
#               inside the mod and "a,b" strings are normalised
#  -DoneMarker: text that must appear in console.log before Workbench is closed (e.g. "validation finished")
# Never clicks a "Script Authorization Required" dialog: it prints the dialog text and kills this instance.
# Exit codes: 2 slot never free, 3 script compile failed, 4 wrong addon source, 5 a resource build failed (outputs missing).
# Ends by printing script errors (SCRIPT (E)) and the plugin's own [..] lines from console.log.
# One test slot for all sessions: waits for game_test.lock (shared with game_test.ps1), so only one session runs
# command-line Workbench or a test game at a time, and no resource build happens under a running test game.
# Waiters take the free slot in the order of test_priority.txt (see Get-TestAhead in addon_source.ps1).
# Idle gate (user rule 2026-10-12): the Workbench window pops up, so like game_test.ps1 it only starts after the user
# has been idle for -WaitIdleSec (default 180). Use -WaitIdleSec 0 only when the user said "run now".
param([string]$Mod, [string]$Plugin, [string]$Extra = "", [string[]]$WaitFiles = @(), [string]$DoneMarker = "", [int]$TimeoutSec = 1500, [int]$MaxWaitMin = 480, [int]$WaitIdleSec = 180)
$wb = "E:\SteamLibrary\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
$wbRoot = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench"
. (Join-Path $PSScriptRoot "addon_source.ps1")
if (Test-Path $Mod) { $modDir = (Resolve-Path $Mod).Path } else { $modDir = Join-Path "$wbRoot\addons" $Mod }
if (-not (Test-Path "$modDir\addon.gproj")) { "no addon.gproj in $modDir"; exit 1 }
# -WaitFiles: accept "a,b" as one string (powershell -File) and absolute paths inside the mod (made relative) - absolute
# paths were joined onto $modDir and never existed, so an import run held the slot until its timeout (Sd.Kfz. 222, 2026-10-13)
$WaitFiles = @($WaitFiles | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim().Trim('"').Trim("'") } | Where-Object { $_ -ne "" } | ForEach-Object {
    if ($_ -match '^[A-Za-z]:|^\\\\') {
        $full = [System.IO.Path]::GetFullPath($_); $root = [System.IO.Path]::GetFullPath($modDir).TrimEnd('\') + '\'
        if ($full.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase)) { $full.Substring($root.Length) } else { "WaitFiles path outside the mod: $_" | Write-Host; $full }
    } else { $_.TrimStart('/', '\') } })
$lockPath = Join-Path $wbRoot "game_test.lock"
$lock = $null
$waitStart = Get-Date
$said = $false
$saidPrio = $false
$saidAhead = $false
$saidIdle = $false
$qw = New-TestWait $wbRoot $modDir "wb"
$readySince = $null
while (-not $lock) {
    $prio = Test-OtherPriority $wbRoot $modDir
    $idleOk = ((Get-UserIdleSec) -ge $WaitIdleSec)
    Update-TestWait $qw ((-not $prio) -and $idleOk)
    if ($prio) { $readySince = $null; if (-not $saidPrio) { "test slot reserved for $prio (game_test.priority) - waiting"; $saidPrio = $true } }
    elseif (-not $idleOk) { $readySince = $null; if (-not $saidIdle) { "waiting until the user has been idle for $WaitIdleSec s"; $saidIdle = $true } }
    else {
        # wait 12 s after registering/becoming ready so higher-ranked waiters' ready flags are current
        if (-not $readySince) { $readySince = Get-Date }
        $ahead = Get-TestAhead $wbRoot $qw
        if ($ahead) { if (-not $saidAhead) { "higher-priority test waiting ($ahead, test_priority.txt) - waiting"; $saidAhead = $true } }
        elseif (((Get-Date) - $readySince).TotalSeconds -lt 12) { }
        else {
            try { $lock = [System.IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None') } catch { $lock = $null }
            if ($lock) { break }
            if (-not $said) { "another Workbench/game test holds $lockPath - waiting"; $said = $true }
        }
    }
    if (((Get-Date) - $waitStart).TotalMinutes -gt $MaxWaitMin) { Remove-TestWait $qw; "another test run kept the lock - Workbench not started"; exit 2 }
    Start-Sleep -Seconds 5
}
Remove-TestWait $qw
$info = [System.Text.Encoding]::UTF8.GetBytes("$Mod wb.ps1 pid=$PID since " + (Get-Date -Format s))
$lock.SetLength(0); $lock.Write($info, 0, $info.Length); $lock.Flush()
if ($said) { "got the test slot after " + [int]((Get-Date) - $waitStart).TotalSeconds + " s" }
try {
$addonsDir = "E:/SteamLibrary/steamapps/common/Arma Reforger/addons,E:/ArmaReforger/Mods/addons,C:/Users/onlin/Documents/My Games/ArmaReforgerWorkbench/addons"
$argList = "-gproj `"$modDir\addon.gproj`" -addonsDir `"$addonsDir`" -wbModule=ResourceManager -plugin=$Plugin $Extra"
$before = Get-Date
$p = Start-Process -FilePath $wb -ArgumentList $argList -WorkingDirectory (Split-Path $wb) -PassThru
$deadline = $before.AddSeconds($TimeoutSec)
$logDir = $null
$scriptFailed = $false
$sourceChecked = $false
$sourceWrong = $false
$buildFailed = $false
$buildFailedAt = $null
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
        "ABORTED: Workbench asked for script authorization ('" + $dlg.MainWindowTitle + "') - not clicked; remove the FileIO cause"
        break
    }
    if (-not $logDir) {
        # several Workbench instances (other sessions) may start at the same time: take the new log folder
        # whose console.log names this project's addon.gproj
        $gprojLine = "gproj: '" + $modDir.Replace('\', '/') + "/addon.gproj'"
        $logDir = Get-ChildItem "$wbRoot\logs" -Directory | Where-Object { $_.CreationTime -ge $before.AddSeconds(-5) } | Sort-Object CreationTime | Where-Object {
            $t = Get-Content (Join-Path $_.FullName "console.log") -Raw -ErrorAction SilentlyContinue
            $t -and $t.Contains($gprojLine) } | Select-Object -Last 1
    }
    if ($logDir) {
        $c = Get-Content (Join-Path $logDir.FullName "console.log") -Raw -ErrorAction SilentlyContinue
        # the project must be loaded from the Workbench addons folder, not a published copy with the same GUID
        if (-not $sourceChecked) {
            $src = Test-AddonSource $c $modDir
            if ($src) {
                $sourceChecked = $true; $src.Msg
                if (-not $src.Ok) { $sourceWrong = $true; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; break }
            }
        }
        # scripts failed to compile: the plugin will never run, stop waiting
        if ($c -and $c.Contains("Can't compile")) { $scriptFailed = $true; Start-Sleep -Seconds 3; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; "SCRIPT COMPILE FAILED"; break }
        # a resource build failed (e.g. "Texture width/height for DXT compression must be divisible by 4"): its output
        # never appears, so waiting for -WaitFiles would hold the shared slot until the timeout (SilvaCompass icon,
        # 2026-10-12). Give other queued builds 20 s, then stop if outputs are still missing.
        if ($WaitFiles.Count -gt 0 -and $c -and $c.Contains("Build failed")) {
            if (-not $buildFailedAt) { $buildFailedAt = Get-Date }
            elseif (((Get-Date) - $buildFailedAt).TotalSeconds -ge 20) {
                $missing = @($WaitFiles | Where-Object { -not (Test-Path (Join-Path $modDir $_)) })
                if ($missing.Count -gt 0) {
                    $buildFailed = $true
                    Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
                    "RESOURCE BUILD FAILED - outputs missing: " + ($missing -join ", ")
                    $c -split "`n" | Where-Object { $_ -match "RESOURCES \(E\)|Build failed" } | Select-Object -First 10
                    break
                }
            }
        }
    }
    if ($WaitFiles.Count -eq 0 -and $DoneMarker -eq "") { continue }
    $ok = $true
    foreach ($f in $WaitFiles) { if (-not (Test-Path (Join-Path $modDir $f))) { $ok = $false; break } }
    if ($ok -and $DoneMarker -ne "") {
        if (-not $logDir) { $ok = $false }
        else {
            $c = Get-Content (Join-Path $logDir.FullName "console.log") -Raw -ErrorAction SilentlyContinue
            if (-not $c -or -not $c.Contains($DoneMarker)) { $ok = $false }
        }
    }
    if ($ok) {
        # Let Workbench exit by itself if the plugin calls Workbench.Exit() (preferred): a kill can interrupt
        # cache/resource writes. Only kill when it has not exited after 60 s.
        for ($i = 0; $i -lt 60 -and -not $p.HasExited; $i++) { Start-Sleep -Seconds 1 }
        if (-not $p.HasExited) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            "closed (killed) after outputs appeared - plugin did not call Workbench.Exit()"
        } else { "Workbench exited by itself" }
        break
    }
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; "TIMEOUT - killed" }
"elapsed: " + [int]((Get-Date) - $before).TotalSeconds + " s"
if ($logDir) {
    $log = Join-Path $logDir.FullName "console.log"
    "log: " + $log
    Select-String -Path $log -Pattern "SCRIPT    \(E\)" | Select-Object -First 30 | ForEach-Object { $_.Line }
    Select-String -Path $log -Pattern "SCRIPT       : \[" | Select-Object -Last 40 | ForEach-Object { $_.Line }
}
foreach ($f in $WaitFiles) { "{0}  {1}" -f (Test-Path (Join-Path $modDir $f)), $f }
if (-not $sourceChecked) { "addon source NOT CHECKED (no Loaded addons list in the log)" }
if ($scriptFailed) { exit 3 }
if ($sourceWrong) { exit 4 }
if ($buildFailed) { exit 5 }
} finally {
    # release the slot even on exit/kill paths; callers often run wb.ps1 and game_test.ps1 in one process
    if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
    $lock.Close()
}
