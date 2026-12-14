# Dot-sourced by wb.ps1 and game_test.ps1.
# A published mod also exists as a packed copy in E:\ArmaReforger\Mods\addons with the SAME GUID as our
# Workbench project. Development and automated tests must use the Workbench project; only the user's server
# tests use the published copy. This reads the "Loaded addons:" list that Workbench and the game write to
# console.log and checks that the project's GUID was loaded from $modDir, not from a packed copy.
# Returns $null while the list is not in the log yet, otherwise @{ Ok = $bool; Msg = "..." }.
function Test-AddonSource([string]$logText, [string]$modDir) {
    if (-not $logText) { return $null }
    $at = $logText.IndexOf("Loaded addons:")
    if ($at -lt 0) { return $null }
    $guid = ([regex]::Match((Get-Content "$modDir\addon.gproj" -Raw), 'GUID\s+"([0-9A-Fa-f]{16})"')).Groups[1].Value.ToUpper()
    $expected = ($modDir.Replace('\', '/').TrimEnd('/') + "/addon.gproj").ToLower()
    $loaded = @()
    foreach ($line in ($logText.Substring($at) -split "`r?`n" | Select-Object -Skip 1)) {
        $m = [regex]::Match($line, "gproj: '(.+?)' guid: '([0-9A-Fa-f]+)'")
        if (-not $m.Success) { break }
        if ($m.Groups[2].Value.ToUpper() -eq $guid) { $loaded += $m.Groups[1].Value }
    }
    if ($loaded.Count -eq 0) { return @{ Ok = $false; Msg = "ADDON SOURCE WRONG: GUID $guid is not in the Loaded addons list" } }
    $bad = $loaded | Where-Object { $_.ToLower() -ne $expected }
    if ($bad) { return @{ Ok = $false; Msg = "ADDON SOURCE WRONG: GUID $guid loaded from " + ($loaded -join ", ") + " - expected the Workbench project $expected (published packed copy?)" } }
    return @{ Ok = $true; Msg = "addon source OK: $guid from " + $loaded[0] }
}

# Test-slot priority (set by the DEV orchestrator when the user wants one mod tested first): <wbRoot>\game_test.priority
# holds a project folder name. While it names another project, wb.ps1/game_test.ps1 do not take the slot. Ignored when
# empty or older than 4 h (a forgotten file must not block everyone).
function Test-OtherPriority([string]$wbRoot, [string]$modDir) {
    $f = Join-Path $wbRoot "game_test.priority"
    $i = Get-Item $f -ErrorAction SilentlyContinue
    if (-not $i -or ((Get-Date) - $i.LastWriteTime).TotalHours -gt 4) { return $null }
    $who = ("" + (Get-Content $f -Raw -ErrorAction SilentlyContinue)).Trim()
    if ($who -eq "" -or $who -eq (Split-Path $modDir -Leaf)) { return $null }
    return $who
}

# Seconds since the user's last keyboard/mouse input (idle gate: windows that pop up - command-line Workbench and test
# games - only start after the user has been idle, default 180 s).
if (-not ("TqIdle" -as [type])) {
    Add-Type @'
using System; using System.Runtime.InteropServices;
public class TqIdle { [StructLayout(LayoutKind.Sequential)] struct LII { public uint cbSize; public uint dwTime; }
 [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LII p);
 public static uint Seconds() { LII l = new LII(); l.cbSize=(uint)Marshal.SizeOf(l); GetLastInputInfo(ref l); return ((uint)Environment.TickCount - l.dwTime)/1000; } }
'@
}
function Get-UserIdleSec { return [TqIdle]::Seconds() }

# Priority queue for the test slot. <wbRoot>\test_priority.txt lists project folder names, highest priority first
# ('#' = comment); unlisted projects come after all listed ones. Every waiting wb.ps1/game_test.ps1 keeps a heartbeat
# file in <wbRoot>\test_queue (rewritten every poll, ignored after 60 s or when its process is gone). A waiter that is
# ready (game_test: user idle long enough) only takes the free slot when no ready waiter ranks above it
# (rank, then whoever registered first).
function Get-TestRank([string]$wbRoot, [string]$mod) {
    $f = Join-Path $wbRoot "test_priority.txt"
    if (-not (Test-Path $f)) { return 1000 }
    $names = @(Get-Content $f | ForEach-Object { ($_ -replace '#.*$', '').Trim() } | Where-Object { $_ -ne "" })
    for ($i = 0; $i -lt $names.Count; $i++) { if ($names[$i] -eq $mod) { return $i } }
    return 1000
}
function New-TestWait([string]$wbRoot, [string]$modDir, [string]$kind) {
    $dir = Join-Path $wbRoot "test_queue"
    New-Item -ItemType Directory -Force $dir | Out-Null
    $mod = Split-Path $modDir -Leaf
    return @{ Path = (Join-Path $dir ("{0}__{1}_{2}.wait" -f $mod, $PID, [guid]::NewGuid().ToString("N").Substring(0, 6)));
              Mod = $mod; Kind = $kind; Since = (Get-Date).ToUniversalTime().Ticks }
}
function Update-TestWait($w, [bool]$ready) {
    $line = "{0}|{1}|{2}|{3}|{4}" -f $w.Mod, $PID, $w.Since, [int]$ready, $w.Kind
    try { [System.IO.File]::WriteAllText($w.Path, $line) } catch {}
}
function Remove-TestWait($w) { if ($w) { Remove-Item $w.Path -Force -ErrorAction SilentlyContinue } }
# Returns $null when it is this waiter's turn, otherwise the name of the ready project that goes first.
function Get-TestAhead([string]$wbRoot, $w) {
    $myRank = Get-TestRank $wbRoot $w.Mod
    foreach ($f in Get-ChildItem (Join-Path $wbRoot "test_queue") -Filter *.wait -ErrorAction SilentlyContinue) {
        if ($f.FullName -eq $w.Path) { continue }
        if (((Get-Date) - $f.LastWriteTime).TotalSeconds -gt 60) { Remove-Item $f.FullName -Force -ErrorAction SilentlyContinue; continue }
        $p = ("" + (Get-Content $f.FullName -Raw -ErrorAction SilentlyContinue)).Trim() -split '\|'
        if ($p.Count -lt 4 -or $p[3] -ne "1") { continue }
        if (-not (Get-Process -Id ([int]$p[1]) -ErrorAction SilentlyContinue)) { Remove-Item $f.FullName -Force -ErrorAction SilentlyContinue; continue }
        $r = Get-TestRank $wbRoot $p[0]
        if ($r -lt $myRank -or ($r -eq $myRank -and [long]$p[2] -lt $w.Since)) { return $p[0] }
    }
    return $null
}
